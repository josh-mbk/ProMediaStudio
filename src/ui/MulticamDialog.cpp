#include "ui/MulticamDialog.h"
#include <QAudioDevice>
#include <QCameraDevice>
#include <QCamera>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMediaDevices>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

MulticamDialog::MulticamDialog(const QList<promedia::MulticamSlot>& existing, bool audioFollows, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(tr("Configuration du multicam"));
    resize(760, 560);
    auto* root = new QVBoxLayout(this);

    auto* intro = new QLabel(tr("Choisissez le nombre de caméras (1 à 16), puis associez à chacune une caméra et, "
                                "si besoin, une entrée audio. Une scène plein cadre est créée par caméra."));
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Nombre de caméras :")));
    m_count = new QSpinBox;
    m_count->setRange(1, 16);
    m_count->setValue(qBound(1, existing.isEmpty() ? 4 : int(existing.size()), 16));
    top->addWidget(m_count);
    top->addStretch();
    root->addLayout(top);

    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto* holder = new QWidget;
    auto* rowsLay = new QVBoxLayout(holder);
    scroll->setWidget(holder);
    root->addWidget(scroll, 1);

    const auto cams = QMediaDevices::videoInputs();
    const auto auds = QMediaDevices::audioInputs();

    for (int i = 0; i < 16; ++i) {
        Row r;
        r.box = new QWidget;
        auto* h = new QHBoxLayout(r.box);
        h->setContentsMargins(0, 2, 0, 2);
        auto* num = new QLabel(QString("%1").arg(i + 1));
        num->setMinimumWidth(22);
        QFont f = num->font();
        f.setBold(true);
        num->setFont(f);
        r.label = new QLineEdit;
        r.label->setMaximumWidth(130);
        r.label->setPlaceholderText(tr("Nom"));
        r.camera = new QComboBox;
        r.camera->addItem(tr("— Aucune caméra —"), QString());
        for (const auto& c : cams)
            r.camera->addItem(c.description(), QString::fromLatin1(c.id().toHex()));
        r.audio = new QComboBox;
        r.audio->addItem(tr("— Aucun audio lié —"), QString());
        for (const auto& a : auds)
            r.audio->addItem(a.description(), QString::fromLatin1(a.id().toHex()));
        h->addWidget(num);
        h->addWidget(r.label);
        h->addWidget(r.camera, 3);
        h->addWidget(r.audio, 3);

        // valeurs initiales : configuration existante, sinon caméras détectées dans l'ordre
        QString camId, audId, name = QString("CAM %1").arg(i + 1);
        if (i < existing.size()) {
            camId = existing[i].camera;
            audId = existing[i].audio;
            name = existing[i].label;
        } else if (existing.isEmpty() && i < cams.size()) {
            camId = QString::fromLatin1(cams[i].id().toHex());
        }
        r.label->setText(name);
        r.camera->setCurrentIndex(qMax(0, r.camera->findData(camId)));
        r.audio->setCurrentIndex(qMax(0, r.audio->findData(audId)));
        rowsLay->addWidget(r.box);
        m_rows.append(r);
    }
    rowsLay->addStretch();

    m_follow = new QCheckBox(tr("L'audio suit la vidéo (seul l'audio de la caméra à l'antenne reste ouvert)"));
    m_follow->setChecked(audioFollows);
    m_multiview = new QCheckBox(tr("Créer aussi une scène « MULTIVUE » avec toutes les caméras en grille"));
    m_multiview->setChecked(true);
    root->addWidget(m_follow);
    root->addWidget(m_multiview);

    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    root->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_count, &QSpinBox::valueChanged, this, [this] { updateVisibleRows(); });
    updateVisibleRows();
}

void MulticamDialog::updateVisibleRows() {
    for (int i = 0; i < m_rows.size(); ++i)
        m_rows[i].box->setVisible(i < m_count->value());
}

QList<promedia::MulticamSlot> MulticamDialog::selectedSlots() const {
    QList<promedia::MulticamSlot> out;
    for (int i = 0; i < m_count->value() && i < m_rows.size(); ++i) {
        const QString cam = m_rows[i].camera->currentData().toString();
        if (cam.isEmpty())
            continue;
        promedia::MulticamSlot s;
        s.label = m_rows[i].label->text().trimmed().isEmpty() ? QString("CAM %1").arg(i + 1)
                                                              : m_rows[i].label->text().trimmed();
        s.camera = cam;
        s.audio = m_rows[i].audio->currentData().toString();
        out.append(s);
    }
    return out;
}

bool MulticamDialog::audioFollows() const { return m_follow->isChecked(); }
bool MulticamDialog::createMultiview() const { return m_multiview->isChecked(); }
