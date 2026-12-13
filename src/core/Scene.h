#pragma once
#include "core/Export.h"
#include "core/SceneItem.h"
#include <QJsonObject>
#include <memory>

namespace promedia {

/// Une scène : une pile de calques. items[0] est le calque du fond, le dernier est au-dessus.
class PROMEDIA_EXPORT Scene {
public:
    explicit Scene(QString name = {}) : name(std::move(name)) {}

    std::shared_ptr<SceneItem> find(const QString& id) const;
    void add(std::shared_ptr<SceneItem> item) { items.append(std::move(item)); }
    void remove(const QString& id);
    void moveUp(const QString& id);   ///< vers l'avant-plan
    void moveDown(const QString& id); ///< vers l'arrière-plan

    QJsonObject toJson() const;
    static std::shared_ptr<Scene> fromJson(const QJsonObject& json,
                                           QHash<QString, std::shared_ptr<Source>>* pool = nullptr);

    QString name;
    bool generated = false;   ///< créée automatiquement par la configuration multicam
    QList<std::shared_ptr<SceneItem>> items;
};

} // namespace promedia
