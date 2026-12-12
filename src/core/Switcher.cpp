#include "core/Switcher.h"
#include <QPainter>
#include <algorithm>
#include <utility>

namespace promedia {

QString Switcher::typeName(Type t) {
    switch (t) {
    case Type::Cut: return QStringLiteral("Coupure");
    case Type::Fade: return QStringLiteral("Fondu");
    case Type::WipeRight: return QStringLiteral("Volet →");
    case Type::WipeLeft: return QStringLiteral("Volet ←");
    case Type::SlideLeft: return QStringLiteral("Glissement ←");
    case Type::SlideUp: return QStringLiteral("Glissement ↑");
    }
    return {};
}

QList<Switcher::Type> Switcher::allTypes() {
    return {Type::Cut, Type::Fade, Type::WipeRight, Type::WipeLeft, Type::SlideLeft, Type::SlideUp};
}

void Switcher::clamp(int sceneCount) {
    const int last = std::max(0, sceneCount - 1);
    program = std::clamp(program, 0, last);
    preview = std::clamp(preview, 0, last);
    m_running = false;
}

bool Switcher::cut() {
    if (m_running || preview == program)
        return false;
    std::swap(program, preview);
    return true;
}

bool Switcher::take() {
    if (m_running || preview == program)
        return false;
    if (type == Type::Cut || durationMs <= 0)
        return cut();
    m_running = true;
    m_from = program;
    m_to = preview;
    m_type = type;
    m_duration = durationMs;
    m_clock.start();
    return true;
}

Switcher::State Switcher::update() {
    if (!m_running)
        return {};
    const float t = float(m_clock.elapsed()) / float(std::max(1, m_duration));
    if (t >= 1.0f) {
        m_running = false;
        program = m_to;       // la scène d'aperçu passe à l'antenne,
        preview = m_from;     // l'ancien programme devient l'aperçu (comme vMix)
        return {};
    }
    return {true, t, m_from, m_to, m_type};
}

QImage Switcher::blend(Type type, const QImage& from, const QImage& to, float t) {
    if (from.isNull() || to.isNull() || from.size() != to.size())
        return to.isNull() ? from : to;
    const float e = t * t * (3.0f - 2.0f * t);   // accélération douce
    const int w = from.width(), h = from.height();
    QImage out(from.size(), QImage::Format_RGBA8888_Premultiplied);
    QPainter p(&out);
    switch (type) {
    case Type::Cut:
        p.drawImage(0, 0, to);
        break;
    case Type::Fade:
        p.drawImage(0, 0, from);
        p.setOpacity(e);
        p.drawImage(0, 0, to);
        break;
    case Type::WipeRight: {
        p.drawImage(0, 0, from);
        const int ww = int(w * e);
        p.drawImage(QRect(0, 0, ww, h), to, QRect(0, 0, ww, h));
        break;
    }
    case Type::WipeLeft: {
        p.drawImage(0, 0, from);
        const int ww = int(w * e);
        p.drawImage(QRect(w - ww, 0, ww, h), to, QRect(w - ww, 0, ww, h));
        break;
    }
    case Type::SlideLeft: {
        const int dx = int(w * e);
        p.drawImage(-dx, 0, from);
        p.drawImage(w - dx, 0, to);
        break;
    }
    case Type::SlideUp: {
        const int dy = int(h * e);
        p.drawImage(0, -dy, from);
        p.drawImage(0, h - dy, to);
        break;
    }
    }
    p.end();
    return out;
}

} // namespace promedia
