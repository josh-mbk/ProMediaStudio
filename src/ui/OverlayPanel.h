#pragma once
#include "core/Overlay.h"
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;

/// Habillage d'antenne et déroulement de journal : bandeau titre, liste de sujets,
/// bandeau défilant, EN DIRECT, horloge, logo.
class OverlayPanel : public QWidget {
    Q_OBJECT
public:
    explicit OverlayPanel(promedia::Overlay* overlay, QWidget* parent = nullptr);
    /// Recharge les champs depuis l'habillage (après ouverture d'un projet).
    void reload();

private:
    void syncRundown();
    void showEntry(int row);
    void toggleLowerThird();

    promedia::Overlay* m_o;
    QLineEdit *m_title, *m_subtitle, *m_tickerLabel, *m_tickerText, *m_channel;
    QPushButton *m_ltBtn, *m_tickerBtn;
    QListWidget* m_list;
    QSlider* m_speed;
    QCheckBox *m_live, *m_clock;
    bool m_loading = false;
};
