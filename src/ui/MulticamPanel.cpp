#include "ui/MulticamPanel.h"
#include "audio/AudioChannel.h"
#include <QFrame>
#include <QLayoutItem>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

using namespace promedia;

static float tileLevel(float peak) {
    const float db = 20.0f * std::log10(std::max(peak, 1e-5f));
    return std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
}

// ---------------- CameraTile ----------------
CameraTile::CameraTile(int number, const QString& label, int sceneIndex, std::weak_ptr<Scene> scene,
                       QPointer<AudioChannel> audio, QWidget* parent)
    : QWidget(parent), m_number(number), m_sceneIndex(sceneIndex), m_label(label), m_scene(std::move(scene)),
      m_audio(audio) {
    setMinimumSize(150, 96);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setToolTip(tr("Clic : mettre en aperçu — Double-clic : envoyer à l'antenne — Touche %1 : aperçu").arg(number % 10));
    setAccessibleName(tr("Caméra %1 : %2").arg(number).arg(label));
}

void CameraTile::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(12, 12, 16));
    const QRect vid(3, 3, width() - 6, height() - 6 - 22);
    if (auto sc = m_scene.lock()) {
        if (!sc->items.isEmpty()) {
            const QImage img = sc->items.first()->source()->frame();
            if (!img.isNull()) {
                const QSize s = img.size().scaled(vid.size(), Qt::KeepAspectRatio);
                p.drawImage(QRect(QPoint(vid.x() + (vid.width() - s.width()) / 2, vid.y() + (vid.height() - s.height()) / 2), s), img);
            }
        }
    }
    // numéro
    QFont f = font();
    f.setBold(true);
    p.setFont(f);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 170));
    p.drawRoundedRect(QRect(8, 8, 28, 22), 4, 4);
    p.setPen(Qt::white);
    p.drawText(QRect(8, 8, 28, 22), Qt::AlignCenter, QString::number(m_number));
    // nom
    p.drawText(QRect(6, height() - 22, width() - 12, 14), Qt::AlignLeft | Qt::AlignVCenter, m_label);
    // niveaux audio
    if (m_audio) {
        m_l = std::max(tileLevel(m_audio->peakLeft()), m_l - 0.04f);
        m_r = std::max(tileLevel(m_audio->peakRight()), m_r - 0.04f);
        const int bw = width() - 12;
        p.fillRect(QRect(6, height() - 8, bw, 2), QColor(40, 40, 46));
        p.fillRect(QRect(6, height() - 5, bw, 2), QColor(40, 40, 46));
        p.fillRect(QRect(6, height() - 8, int(bw * m_l), 2), QColor(70, 210, 100));
        p.fillRect(QRect(6, height() - 5, int(bw * m_r), 2), QColor(70, 210, 100));
    }
    // bordure : rouge = antenne, vert = aperçu
    const QColor c = m_program ? QColor(225, 40, 55) : (m_preview ? QColor(40, 190, 90) : QColor(60, 60, 70));
    p.setPen(QPen(c, 3));
    p.setBrush(Qt::NoBrush);
    p.drawRect(rect().adjusted(1, 1, -2, -2));
    if (m_program || m_preview) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        const QString t = m_program ? QStringLiteral("PGM") : QStringLiteral("PVW");
        const QRect tag(width() - 44, 8, 36, 18);
        p.drawRoundedRect(tag, 3, 3);
        p.setPen(Qt::white);
        p.drawText(tag, Qt::AlignCenter, t);
    }
}

void CameraTile::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton)
        emit clicked(m_sceneIndex);
}

void CameraTile::mouseDoubleClickEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton)
        emit doubleClicked(m_sceneIndex);
}

// ---------------- MulticamPanel ----------------
MulticamPanel::MulticamPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);
    auto* top = new QHBoxLayout;
    auto* cfg = new QPushButton(tr("Configurer le multicam…"));
    cfg->setToolTip(tr("Choisir de 1 à 16 caméras et leur audio"));
    top->addWidget(cfg);
    top->addStretch();
    root->addLayout(top);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    m_holder = new QWidget;
    m_grid = new QGridLayout(m_holder);
    m_grid->setSpacing(6);
    scroll->setWidget(m_holder);
    root->addWidget(scroll, 1);
    connect(cfg, &QPushButton::clicked, this, &MulticamPanel::configureRequested);
    m_timer.setInterval(40);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        for (auto* t : m_holder->findChildren<CameraTile*>())
            t->update();
    });
    m_timer.start();
}

void MulticamPanel::rebuild(const QList<MulticamSlot>& camSlots, const QList<std::shared_ptr<Scene>>& scenes,
                            const QList<QPointer<AudioChannel>>& audio) {
    while (QLayoutItem* it = m_grid->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }
    if (camSlots.isEmpty()) {
        auto* hint = new QLabel(tr("Aucune caméra configurée.\nCliquez sur « Configurer le multicam… »."));
        hint->setAlignment(Qt::AlignCenter);
        m_grid->addWidget(hint, 0, 0);
        return;
    }
    const int n = int(camSlots.size());
    const int cols = n == 1 ? 1 : std::max(2, int(std::ceil(std::sqrt(double(n)))));
    for (int i = 0; i < n; ++i) {
        const int si = camSlots[i].sceneIndex;
        std::weak_ptr<Scene> sc;
        if (si >= 0 && si < scenes.size())
            sc = scenes[si];
        auto* tile = new CameraTile(i + 1, camSlots[i].label, si, sc, i < audio.size() ? audio[i] : QPointer<AudioChannel>());
        tile->setState(si == m_program, si == m_preview);
        connect(tile, &CameraTile::clicked, this, &MulticamPanel::previewRequested);
        connect(tile, &CameraTile::doubleClicked, this, &MulticamPanel::takeRequested);
        m_grid->addWidget(tile, i / cols, i % cols);
    }
}

void MulticamPanel::setStates(int programScene, int previewScene) {
    m_program = programScene;
    m_preview = previewScene;
    for (auto* t : m_holder->findChildren<CameraTile*>())
        t->setState(t->sceneIndex() == programScene, t->sceneIndex() == previewScene && previewScene != programScene);
}
