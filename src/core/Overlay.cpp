#include "core/Overlay.h"
#include <QDateTime>
#include <QFontMetrics>
#include <QJsonArray>
#include <QPainter>
#include <algorithm>
#include <cmath>

namespace promedia {

void Overlay::paint(QImage& frame) {
    if (!m_clock.isValid())
        m_clock.start();
    const qint64 now = m_clock.elapsed();
    const float dt = m_last < 0 ? 0.0f : float(now - m_last) / 1000.0f;
    m_last = now;

    const float target = ltVisible ? 1.0f : 0.0f;
    const float step = dt / 0.45f;
    m_lt = target > m_lt ? std::min(target, m_lt + step) : std::max(target, m_lt - step);

    if (m_logoLoaded != logoPath) {
        m_logo = logoPath.isEmpty() ? QImage() : QImage(logoPath);
        m_logoLoaded = logoPath;
    }
    if (m_lt <= 0.001f && !tickerVisible && !showLive && !showClock && m_logo.isNull())
        return;

    const int W = frame.width(), H = frame.height();
    QPainter p(&frame);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QColor white(255, 255, 255);

    // ---------- bandeau défilant ----------
    const int th = tickerVisible ? int(H * 0.055) : 0;
    if (tickerVisible) {
        QFont f;
        f.setPixelSize(std::max(8, int(th * 0.52)));
        f.setBold(true);
        p.setFont(f);
        const QFontMetrics fm(f);
        p.fillRect(QRect(0, H - th, W, th), QColor(15, 15, 20, 235));
        const int labelW = fm.horizontalAdvance(tickerLabel) + th;
        const QRect lab(0, H - th, labelW, th);
        p.fillRect(lab, accent);
        p.setPen(white);
        p.drawText(lab, Qt::AlignCenter, tickerLabel);

        const QString text = (tickerText.isEmpty() ? QStringLiteral(" ") : tickerText) + QStringLiteral("      •      ");
        const int tw = std::max(1, fm.horizontalAdvance(text));
        const float speed = tickerSpeed * (H / 1080.0f);
        m_tickerOffset = std::fmod(m_tickerOffset + dt * speed, float(tw));
        p.save();
        p.setClipRect(QRect(labelW, H - th, W - labelW, th));
        for (int x = labelW - int(m_tickerOffset); x < W; x += tw)
            p.drawText(QRect(x, H - th, tw, th), Qt::AlignVCenter | Qt::AlignLeft, text);
        p.restore();
    }

    // ---------- bandeau titre ----------
    if (m_lt > 0.001f) {
        const float e = m_lt * m_lt * (3.0f - 2.0f * m_lt);
        const int boxH = int(H * 0.14), boxW = int(W * 0.52), margin = int(W * 0.04);
        const int y = H - th - margin / 2 - boxH;
        const int x = int(-boxW + (margin + boxW) * e);
        p.fillRect(QRect(x, y, boxW, boxH), QColor(15, 15, 20, 228));
        p.fillRect(QRect(x, y, std::max(4, int(W * 0.007)), boxH), accent);

        const int pad = int(boxH * 0.2);
        QFont tf;
        tf.setPixelSize(std::max(8, int(boxH * 0.36)));
        tf.setBold(true);
        QFont sf;
        sf.setPixelSize(std::max(6, int(boxH * 0.23)));
        const QFontMetrics tfm(tf), sfm(sf);
        const int avail = boxW - 2 * pad;
        p.setFont(tf);
        p.setPen(white);
        p.drawText(QRect(x + pad, y + int(boxH * 0.1), avail, int(boxH * 0.5)), Qt::AlignVCenter | Qt::AlignLeft,
                   tfm.elidedText(ltTitle, Qt::ElideRight, avail));
        p.setFont(sf);
        p.setPen(QColor(205, 205, 215));
        p.drawText(QRect(x + pad, y + int(boxH * 0.58), avail, int(boxH * 0.32)), Qt::AlignVCenter | Qt::AlignLeft,
                   sfm.elidedText(ltSubtitle, Qt::ElideRight, avail));
    }

    // ---------- EN DIRECT + nom de la chaîne ----------
    if (showLive) {
        QFont f;
        f.setPixelSize(std::max(8, int(H * 0.028)));
        f.setBold(true);
        p.setFont(f);
        const QFontMetrics fm(f);
        const QString t = QStringLiteral("EN DIRECT");
        const int dot = int(H * 0.035);
        const QRect r(int(W * 0.025), int(H * 0.04), fm.horizontalAdvance(t) + dot + int(H * 0.035), int(H * 0.055));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(210, 30, 50));
        p.drawRoundedRect(r, 4, 4);
        if ((now / 500) % 2 == 0) {
            p.setBrush(white);
            p.drawEllipse(QPoint(r.x() + dot / 2 + int(H * 0.012), r.center().y()), int(H * 0.009), int(H * 0.009));
        }
        p.setPen(white);
        p.drawText(r.adjusted(dot + int(H * 0.012), 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, t);
        if (!channelName.isEmpty()) {
            p.setPen(QColor(0, 0, 0, 160));
            p.drawText(QRect(r.right() + 13, r.y() + 1, W / 2, r.height()), Qt::AlignVCenter | Qt::AlignLeft, channelName);
            p.setPen(white);
            p.drawText(QRect(r.right() + 12, r.y(), W / 2, r.height()), Qt::AlignVCenter | Qt::AlignLeft, channelName);
        }
    }

    // ---------- horloge et logo (coin haut droit) ----------
    int rx = W - int(W * 0.025);
    const int top = int(H * 0.04);
    if (showClock) {
        QFont f;
        f.setPixelSize(std::max(8, int(H * 0.034)));
        f.setBold(true);
        p.setFont(f);
        const QFontMetrics fm(f);
        const QString t = QDateTime::currentDateTime().toString("HH:mm");
        const int tw = fm.horizontalAdvance(t) + 16;
        const QRect r(rx - tw, top, tw, int(H * 0.055));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(15, 15, 20, 200));
        p.drawRoundedRect(r, 4, 4);
        p.setPen(white);
        p.drawText(r, Qt::AlignCenter, t);
        rx -= tw + 12;
    }
    if (!m_logo.isNull()) {
        const QImage scaled = m_logo.scaledToHeight(std::max(8, int(H * 0.09)), Qt::SmoothTransformation);
        p.drawImage(rx - scaled.width(), top, scaled);
    }
    p.end();
}

QJsonObject Overlay::toJson() const {
    QJsonArray rd;
    for (const auto& r : rundown)
        rd.append(QJsonObject{{"title", r.title}, {"subtitle", r.subtitle}});
    return {{"ltTitle", ltTitle}, {"ltSubtitle", ltSubtitle},
            {"tickerVisible", tickerVisible}, {"tickerLabel", tickerLabel}, {"tickerText", tickerText},
            {"tickerSpeed", tickerSpeed}, {"showLive", showLive}, {"showClock", showClock},
            {"channelName", channelName}, {"logoPath", logoPath}, {"accent", accent.name()},
            {"rundown", rd}, {"rundownIndex", rundownIndex}};
}

void Overlay::fromJson(const QJsonObject& o) {
    ltTitle = o["ltTitle"].toString();
    ltSubtitle = o["ltSubtitle"].toString();
    ltVisible = false;   // l'antenne redémarre toujours sans bandeau affiché
    tickerVisible = o["tickerVisible"].toBool(false);
    tickerLabel = o["tickerLabel"].toString("INFO");
    tickerText = o["tickerText"].toString();
    tickerSpeed = o["tickerSpeed"].toInt(120);
    showLive = o["showLive"].toBool(false);
    showClock = o["showClock"].toBool(false);
    channelName = o["channelName"].toString("PROMEDIA STUDIO");
    logoPath = o["logoPath"].toString();
    accent = QColor(o["accent"].toString("#ff3c5a"));
    rundown.clear();
    for (const QJsonValue& v : o["rundown"].toArray())
        rundown.append(RundownItem{v.toObject()["title"].toString(), v.toObject()["subtitle"].toString()});
    rundownIndex = o["rundownIndex"].toInt(-1);
    m_lt = 0;
}

} // namespace promedia
