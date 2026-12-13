#include "core/Scene.h"
#include <QJsonArray>

namespace promedia {

std::shared_ptr<SceneItem> Scene::find(const QString& id) const {
    for (const auto& it : items)
        if (it->id() == id)
            return it;
    return nullptr;
}

void Scene::remove(const QString& id) {
    for (int i = 0; i < items.size(); ++i)
        if (items[i]->id() == id) {
            items.removeAt(i);
            return;
        }
}

void Scene::moveUp(const QString& id) {
    for (int i = 0; i + 1 < items.size(); ++i)
        if (items[i]->id() == id) {
            items.swapItemsAt(i, i + 1);
            return;
        }
}

void Scene::moveDown(const QString& id) {
    for (int i = 1; i < items.size(); ++i)
        if (items[i]->id() == id) {
            items.swapItemsAt(i, i - 1);
            return;
        }
}

QJsonObject Scene::toJson() const {
    QJsonArray arr;
    for (const auto& it : items)
        arr.append(it->toJson());
    return {{"name", name}, {"generated", generated}, {"items", arr}};
}

std::shared_ptr<Scene> Scene::fromJson(const QJsonObject& json, QHash<QString, std::shared_ptr<Source>>* pool) {
    auto scene = std::make_shared<Scene>(json["name"].toString());
    scene->generated = json["generated"].toBool(false);
    for (const QJsonValue& v : json["items"].toArray())
        if (auto item = SceneItem::fromJson(v.toObject(), pool))
            scene->add(item);
    return scene;
}

} // namespace promedia
