#pragma once
#include "core/Export.h"
#include "core/Filter.h"
#include "core/Source.h"
#include <QHash>
#include <QJsonObject>
#include <QTransform>
#include <memory>

namespace promedia {

/// Un calque : une source + position/taille/rotation + chaîne de filtres.
/// Les coordonnées sont en pixels du canevas ; (x, y) = coin haut-gauche avant rotation.
class PROMEDIA_EXPORT SceneItem {
public:
    explicit SceneItem(std::shared_ptr<Source> source);

    const QString& id() const { return m_id; }
    std::shared_ptr<Source> source() const { return m_source; }
    QList<std::shared_ptr<Filter>>& filters() { return m_filters; }

    /// Image de la source après application des filtres actifs (avec cache).
    QImage image();

    /// Donne une taille initiale (taille native, réduite pour tenir dans le canevas).
    void ensureSized(const QSize& canvas);
    void fitToCanvas(const QSize& canvas);
    void stretchToCanvas(const QSize& canvas);
    void centerOn(const QSize& canvas);
    void resetSize();

    QPointF center() const { return {x + w / 2, y + h / 2}; }
    /// Repère local (centré sur l'élément) -> canevas.
    QTransform toCanvas() const;

    QJsonObject toJson() const;
    /// `pool` permet à plusieurs scènes de partager la même source (une caméra ne doit être ouverte qu'une fois).
    static std::shared_ptr<SceneItem> fromJson(const QJsonObject& json,
                                               QHash<QString, std::shared_ptr<Source>>* pool = nullptr);

    bool visible = true, locked = false, sized = false;
    bool autoFit = false;   ///< reste ajusté au canevas (désactivé dès que l'utilisateur déplace l'élément)
    double x = 0, y = 0, w = 0, h = 0, rotation = 0, opacity = 1.0;

private:
    QString m_id;
    std::shared_ptr<Source> m_source;
    QList<std::shared_ptr<Filter>> m_filters;
    QImage m_cache;
    quint64 m_cacheSig = 0;
};

} // namespace promedia
