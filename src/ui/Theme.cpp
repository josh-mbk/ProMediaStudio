#include "ui/Theme.h"
#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

void applyTheme(bool highContrast, int scalePercent) {
    static const QFont baseFont = QApplication::font();
    qApp->setStyle(QStyleFactory::create("Fusion"));

    QPalette p;
    if (highContrast) {
        const QColor black(0, 0, 0), white(255, 255, 255), yellow(255, 221, 0);
        p.setColor(QPalette::Window, black);
        p.setColor(QPalette::WindowText, white);
        p.setColor(QPalette::Base, black);
        p.setColor(QPalette::AlternateBase, QColor(20, 20, 20));
        p.setColor(QPalette::Text, white);
        p.setColor(QPalette::Button, QColor(30, 30, 30));
        p.setColor(QPalette::ButtonText, white);
        p.setColor(QPalette::ToolTipBase, black);
        p.setColor(QPalette::ToolTipText, white);
        p.setColor(QPalette::Highlight, yellow);
        p.setColor(QPalette::HighlightedText, black);
        p.setColor(QPalette::Link, QColor(120, 200, 255));
        p.setColor(QPalette::Disabled, QPalette::Text, QColor(150, 150, 150));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(150, 150, 150));
    } else {
        const QColor base(30, 30, 36), alt(40, 40, 48), text(230, 230, 235), accent(255, 60, 90);
        p.setColor(QPalette::Window, alt);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, alt);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, QColor(52, 52, 62));
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::ToolTipBase, base);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Highlight, accent);
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 120, 130));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 120, 130));
    }
    qApp->setPalette(p);

    QFont f = baseFont;
    const double basePt = baseFont.pointSizeF() > 0 ? baseFont.pointSizeF() : 9.0;
    f.setPointSizeF(basePt * qBound(100, scalePercent, 200) / 100.0);
    qApp->setFont(f);
}
