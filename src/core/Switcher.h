#pragma once
#include "core/Export.h"
#include <QElapsedTimer>
#include <QImage>
#include <QList>
#include <QString>

namespace promedia {

/// Régie vidéo : gère la scène PROGRAMME (à l'antenne) et la scène APERÇU (préparée),
/// ainsi que les transitions entre les deux (coupure, fondu, volets, glissements).
class PROMEDIA_EXPORT Switcher {
public:
    enum class Type { Cut, Fade, WipeRight, WipeLeft, SlideLeft, SlideUp };
    struct State {
        bool running = false;
        float t = 0;               // progression 0..1
        int from = 0, to = 0;      // indices de scènes
        Type type = Type::Cut;
    };

    int program = 0, preview = 0;
    Type type = Type::Fade;
    int durationMs = 500;

    static QString typeName(Type t);
    static QList<Type> allTypes();

    void clamp(int sceneCount);
    /// Lance la transition programme <- aperçu. false si rien à faire.
    bool take();
    /// Coupure immédiate (échange PGM / PVW).
    bool cut();
    /// À appeler à chaque image. Termine la transition (échange PGM / PVW) quand elle est finie.
    State update();
    bool running() const { return m_running; }

    static QImage blend(Type type, const QImage& from, const QImage& to, float t);

private:
    bool m_running = false;
    QElapsedTimer m_clock;
    int m_from = 0, m_to = 0;
    Type m_type = Type::Fade;
    int m_duration = 500;
};

} // namespace promedia
