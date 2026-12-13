#include "core/Project.h"
#include "audio/AudioMixer.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

namespace promedia {

void Project::reset() {
    scenes.clear();
    scenes.append(std::make_shared<Scene>(QObject::tr("Scène 1")));
    current = 0;
    program = 0;
    multicam.clear();
    audioFollowsVideo = true;
    overlay = Overlay();
}

Scene* Project::currentScene() const {
    return (current >= 0 && current < scenes.size()) ? scenes[current].get() : nullptr;
}

QJsonObject Project::toJson(const AudioMixer* mixer) const {
    QJsonArray arr;
    for (const auto& s : scenes)
        arr.append(s->toJson());
    QJsonArray cams;
    for (const auto& c : multicam)
        cams.append(c.toJson());
    QJsonObject o{{"format", "promedia-studio"}, {"version", 2}, {"scenes", arr}, {"currentScene", current},
                  {"programScene", program}, {"multicam", cams}, {"audioFollowsVideo", audioFollowsVideo},
                  {"overlay", overlay.toJson()}};
    if (mixer)
        o["audio"] = mixer->toJson();
    return o;
}

bool Project::fromJson(const QJsonObject& o, AudioMixer* mixer) {
    if (o["format"].toString() != "promedia-studio")
        return false;
    QList<std::shared_ptr<Scene>> loaded;
    QHash<QString, std::shared_ptr<Source>> pool;   // sources partagées entre scènes
    for (const QJsonValue& v : o["scenes"].toArray())
        loaded.append(Scene::fromJson(v.toObject(), &pool));
    if (loaded.isEmpty())
        return false;
    scenes = loaded;
    current = qBound(0, o["currentScene"].toInt(), int(scenes.size()) - 1);
    program = qBound(0, o["programScene"].toInt(current), int(scenes.size()) - 1);
    multicam.clear();
    for (const QJsonValue& v : o["multicam"].toArray())
        multicam.append(MulticamSlot::fromJson(v.toObject()));
    audioFollowsVideo = o["audioFollowsVideo"].toBool(true);
    overlay = Overlay();
    overlay.fromJson(o["overlay"].toObject());
    if (mixer && o.contains("audio"))
        mixer->fromJson(o["audio"].toObject());
    return true;
}

bool Project::save(const QString& path, const AudioMixer* mixer, QString* error) const {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = f.errorString();
        return false;
    }
    f.write(QJsonDocument(toJson(mixer)).toJson(QJsonDocument::Indented));
    return true;
}

bool Project::load(const QString& path, AudioMixer* mixer, QString* error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = f.errorString();
        return false;
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (doc.isNull()) {
        if (error) *error = pe.errorString();
        return false;
    }
    if (!fromJson(doc.object(), mixer)) {
        if (error) *error = QObject::tr("Fichier de projet invalide");
        return false;
    }
    return true;
}

} // namespace promedia
