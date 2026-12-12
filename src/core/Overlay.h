#pragma once
#include "core/Export.h"
#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace promedia {

/// Habillage d'antenne dessiné par-dessus le PROGRAMME (et donc aussi dans l'enregistrement
/// et le stream) : bandeau titre animé, déroulement, bandeau défilant, EN DIRECT, horloge, logo.
class PROMEDIA_EXPORT Overlay {
public:
    struct RundownItem {
        QString title, subtitle;
    };

    // --- bandeau titre (lower third)
    QString ltTitle, ltSubtitle;
    bool ltVisible = false;
    // --- bandeau défilant
    bool tickerVisible = false;
    QString tickerLabel = QStringLiteral("INFO");
    QString tickerText;
    int tickerSpeed = 120;               // pixels par seconde (référence : image de 1080 px de haut)
    // --- incrustations
    bool showLive = false;
    bool showClock = false;
    QString channelName = QStringLiteral("PROMEDIA STUDIO");
    QString logoPath;
    QColor accent = QColor(255, 60, 90);
    // --- déroulement du journal
    QList<RundownItem> rundown;
    int rundownIndex = -1;

    /// Dessine l'habillage sur l'image (à appeler une fois par image de sortie).
    void paint(QImage& frame);

    QJsonObject toJson() const;
    void fromJson(const QJsonObject& json);

private:
    float m_lt = 0;                      // progression d'animation du bandeau (0..1)
    float m_tickerOffset = 0;
    qint64 m_last = -1;
    QElapsedTimer m_clock;
    QImage m_logo;
    QString m_logoLoaded;
};

} // namespace promedia
