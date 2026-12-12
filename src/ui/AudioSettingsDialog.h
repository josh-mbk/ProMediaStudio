#pragma once
#include "audio/AudioChannel.h"
#include <QDialog>
#include <QPointer>

class QCheckBox;
class QDoubleSpinBox;
class QSlider;
class QSpinBox;

/// Réglages audio d'un canal : balance, porte de bruit, compresseur. Appliqués en direct.
class AudioSettingsDialog : public QDialog {
    Q_OBJECT
public:
    AudioSettingsDialog(promedia::AudioChannel* channel, QWidget* parent = nullptr);

private:
    void apply();
    QPointer<promedia::AudioChannel> m_ch;
    QSlider* m_balance;
    QCheckBox *m_gateOn, *m_compOn;
    QSpinBox *m_gateDb, *m_compDb, *m_makeup;
    QDoubleSpinBox* m_ratio;
};
