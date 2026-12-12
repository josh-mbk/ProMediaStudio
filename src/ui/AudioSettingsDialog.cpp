#include "ui/AudioSettingsDialog.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

AudioSettingsDialog::AudioSettingsDialog(promedia::AudioChannel* ch, QWidget* parent) : QDialog(parent), m_ch(ch) {
    setWindowTitle(tr("Réglages audio — %1").arg(ch ? ch->name() : QString()));
    setMinimumWidth(400);
    auto* lay = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    lay->addLayout(form);
    const auto d = ch->dsp();

    m_balance = new QSlider(Qt::Horizontal);
    m_balance->setRange(-100, 100);
    m_balance->setValue(int(d.balance * 100));
    m_balance->setToolTip(tr("Balance gauche / droite"));
    form->addRow(tr("Balance (G ↔ D)"), m_balance);

    m_gateOn = new QCheckBox(tr("Activer la porte de bruit"));
    m_gateOn->setChecked(d.gateOn);
    m_gateDb = new QSpinBox;
    m_gateDb->setRange(-80, -5);
    m_gateDb->setSuffix(" dB");
    m_gateDb->setValue(int(d.gateDb));
    m_gateDb->setToolTip(tr("Le son en dessous de ce seuil est coupé (souffle, bruits de fond)"));
    form->addRow(m_gateOn);
    form->addRow(tr("Seuil de la porte"), m_gateDb);

    m_compOn = new QCheckBox(tr("Activer le compresseur"));
    m_compOn->setChecked(d.compOn);
    m_compDb = new QSpinBox;
    m_compDb->setRange(-60, 0);
    m_compDb->setSuffix(" dB");
    m_compDb->setValue(int(d.compDb));
    m_ratio = new QDoubleSpinBox;
    m_ratio->setRange(1.0, 20.0);
    m_ratio->setSingleStep(0.5);
    m_ratio->setSuffix(" : 1");
    m_ratio->setValue(d.ratio);
    m_makeup = new QSpinBox;
    m_makeup->setRange(0, 24);
    m_makeup->setSuffix(" dB");
    m_makeup->setValue(int(d.makeupDb));
    form->addRow(m_compOn);
    form->addRow(tr("Seuil du compresseur"), m_compDb);
    form->addRow(tr("Taux de compression"), m_ratio);
    form->addRow(tr("Gain de compensation"), m_makeup);

    auto* hint = new QLabel(tr("<i>Conseil voix : porte à −45 dB, compresseur à −18 dB, taux 3:1, compensation +3 dB.</i>"));
    hint->setWordWrap(true);
    lay->addWidget(hint);

    auto* box = new QDialogButtonBox(QDialogButtonBox::Close);
    auto* reset = box->addButton(tr("Réinitialiser"), QDialogButtonBox::ResetRole);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::accept);
    connect(reset, &QPushButton::clicked, this, [this] {
        m_balance->setValue(0);
        m_gateOn->setChecked(false);
        m_gateDb->setValue(-45);
        m_compOn->setChecked(false);
        m_compDb->setValue(-18);
        m_ratio->setValue(3.0);
        m_makeup->setValue(0);
    });

    connect(m_balance, &QSlider::valueChanged, this, &AudioSettingsDialog::apply);
    connect(m_gateOn, &QCheckBox::toggled, this, &AudioSettingsDialog::apply);
    connect(m_compOn, &QCheckBox::toggled, this, &AudioSettingsDialog::apply);
    connect(m_gateDb, &QSpinBox::valueChanged, this, &AudioSettingsDialog::apply);
    connect(m_compDb, &QSpinBox::valueChanged, this, &AudioSettingsDialog::apply);
    connect(m_makeup, &QSpinBox::valueChanged, this, &AudioSettingsDialog::apply);
    connect(m_ratio, &QDoubleSpinBox::valueChanged, this, &AudioSettingsDialog::apply);
}

void AudioSettingsDialog::apply() {
    if (!m_ch)
        return;
    promedia::AudioChannel::Dsp d;
    d.balance = m_balance->value() / 100.0f;
    d.gateOn = m_gateOn->isChecked();
    d.gateDb = float(m_gateDb->value());
    d.compOn = m_compOn->isChecked();
    d.compDb = float(m_compDb->value());
    d.ratio = float(m_ratio->value());
    d.makeupDb = float(m_makeup->value());
    m_ch->setDsp(d);
}
