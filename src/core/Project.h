#pragma once
#include "core/Export.h"
#include "core/Overlay.h"
#include "core/Scene.h"
#include <QString>

namespace promedia {

class AudioMixer;

/// Un emplacement caméra du multicam : libellé, caméra, entrée audio liée et scène générée.
struct MulticamSlot {
    QString label;            // ex. "CAM 1"
    QString camera;           // identifiant de la caméra (hex), vide = aucune
    QString audio;            // identifiant de l'entrée audio liée (hex), vide = aucune
    int sceneIndex = -1;      // scène plein cadre associée

    QJsonObject toJson() const {
        return {{"label", label}, {"camera", camera}, {"audio", audio}, {"scene", sceneIndex}};
    }
    static MulticamSlot fromJson(const QJsonObject& o) {
        return {o["label"].toString(), o["camera"].toString(), o["audio"].toString(), o["scene"].toInt(-1)};
    }
};

/// Collection de scènes + scène active. Sérialisable en JSON.
class PROMEDIA_EXPORT Project {
public:
    Project() { reset(); }

    void reset();
    Scene* currentScene() const;
    QList<std::shared_ptr<Scene>> scenes;
    int current = 0;     ///< scène d'APERÇU (celle qu'on édite)
    int program = 0;     ///< scène à l'ANTENNE (sortie / enregistrement / stream)
    QList<MulticamSlot> multicam;
    bool audioFollowsVideo = true;
    Overlay overlay;

    bool save(const QString& path, const AudioMixer* mixer, QString* error = nullptr) const;
    bool load(const QString& path, AudioMixer* mixer, QString* error = nullptr);

    QJsonObject toJson(const AudioMixer* mixer) const;
    bool fromJson(const QJsonObject& json, AudioMixer* mixer);
};

} // namespace promedia
