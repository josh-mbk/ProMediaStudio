#include "ui/OverlayPanel.h"
#include <QCheckBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QVBoxLayout>

OverlayPanel::OverlayPanel(promedia::Overlay* overlay, QWidget* parent) : QWidget(parent), m_o(overlay) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    scroll->setWidget(page);

    // ---------- bandeau titre ----------
    auto* g1 = new QGroupBox(tr("Bandeau titre"));
    auto* f1 = new QFormLayout(g1);
    m_title = new QLineEdit;
    m_title->setPlaceholderText(tr("Nom / titre"));
    m_subtitle = new QLineEdit;
    m_subtitle->setPlaceholderText(tr("Fonction / sous-titre"));
    m_ltBtn = new QPushButton(tr("Afficher le bandeau"));
    m_ltBtn->setToolTip(tr("Affiche ou masque le bandeau avec une animation"));
    f1->addRow(tr("Titre"), m_title);
    f1->addRow(tr("Sous-titre"), m_subtitle);
    f1->addRow(m_ltBtn);
    root->addWidget(g1);

    // ---------- déroulement ----------
    auto* g2 = new QGroupBox(tr("Déroulement du journal"));
    auto* l2 = new QVBoxLayout(g2);
    m_list = new QListWidget;
    m_list->setMinimumHeight(110);
    m_list->setToolTip(tr("Double-clic : afficher le sujet à l'antenne"));
    l2->addWidget(m_list);
    auto* r2 = new QHBoxLayout;
    auto* add = new QPushButton(tr("+ Ajouter"));
    auto* del = new QPushButton(tr("− Retirer"));
    auto* prev = new QPushButton("◀");
    auto* next = new QPushButton(tr("Suivant ▶"));
    add->setToolTip(tr("Ajoute le titre et le sous-titre saisis ci-dessus à la liste"));
    prev->setToolTip(tr("Sujet précédent"));
    next->setToolTip(tr("Sujet suivant : l'affiche à l'antenne"));
    r2->addWidget(add);
    r2->addWidget(del);
    r2->addWidget(prev);
    r2->addWidget(next);
    l2->addLayout(r2);
    root->addWidget(g2);

    // ---------- bandeau défilant ----------
    auto* g3 = new QGroupBox(tr("Bandeau défilant (flash info)"));
    auto* f3 = new QFormLayout(g3);
    m_tickerLabel = new QLineEdit;
    m_tickerText = new QLineEdit;
    m_tickerText->setPlaceholderText(tr("Texte qui défile en bas de l'écran…"));
    m_speed = new QSlider(Qt::Horizontal);
    m_speed->setRange(40, 400);
    m_tickerBtn = new QPushButton(tr("Afficher le défilement"));
    f3->addRow(tr("Étiquette"), m_tickerLabel);
    f3->addRow(tr("Texte"), m_tickerText);
    f3->addRow(tr("Vitesse"), m_speed);
    f3->addRow(m_tickerBtn);
    root->addWidget(g3);

    // ---------- incrustations ----------
    auto* g4 = new QGroupBox(tr("Incrustations"));
    auto* f4 = new QFormLayout(g4);
    m_live = new QCheckBox(tr("Afficher « EN DIRECT »"));
    m_clock = new QCheckBox(tr("Afficher l'heure"));
    m_channel = new QLineEdit;
    m_channel->setPlaceholderText(tr("Nom de la chaîne"));
    auto* logo = new QPushButton(tr("Choisir un logo…"));
    auto* noLogo = new QPushButton(tr("Retirer le logo"));
    auto* color = new QPushButton(tr("Couleur d'accent…"));
    f4->addRow(m_live);
    f4->addRow(tr("Chaîne"), m_channel);
    f4->addRow(m_clock);
    auto* lr = new QHBoxLayout;
    lr->addWidget(logo);
    lr->addWidget(noLogo);
    f4->addRow(lr);
    f4->addRow(color);
    root->addWidget(g4);
    root->addStretch();

    // ---------- connexions ----------
    connect(m_ltBtn, &QPushButton::clicked, this, &OverlayPanel::toggleLowerThird);
    connect(m_title, &QLineEdit::textChanged, this, [this](const QString& t) { if (!m_loading) m_o->ltTitle = t; });
    connect(m_subtitle, &QLineEdit::textChanged, this, [this](const QString& t) { if (!m_loading) m_o->ltSubtitle = t; });

    connect(add, &QPushButton::clicked, this, [this] {
        if (m_title->text().trimmed().isEmpty()) return;
        auto* it = new QListWidgetItem(QString("%1 — %2").arg(m_title->text(), m_subtitle->text()), m_list);
        it->setData(Qt::UserRole, m_title->text());
        it->setData(Qt::UserRole + 1, m_subtitle->text());
        syncRundown();
    });
    connect(del, &QPushButton::clicked, this, [this] {
        delete m_list->takeItem(m_list->currentRow());
        syncRundown();
    });
    connect(prev, &QPushButton::clicked, this, [this] { if (m_list->count()) showEntry(qMax(0, m_o->rundownIndex - 1)); });
    connect(next, &QPushButton::clicked, this, [this] {
        if (m_list->count()) showEntry(qMin(int(m_list->count()) - 1, m_o->rundownIndex + 1));
    });
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) { showEntry(m_list->row(it)); });

    connect(m_tickerLabel, &QLineEdit::textChanged, this, [this](const QString& t) { if (!m_loading) m_o->tickerLabel = t; });
    connect(m_tickerText, &QLineEdit::textChanged, this, [this](const QString& t) { if (!m_loading) m_o->tickerText = t; });
    connect(m_speed, &QSlider::valueChanged, this, [this](int v) { if (!m_loading) m_o->tickerSpeed = v; });
    connect(m_tickerBtn, &QPushButton::clicked, this, [this] {
        m_o->tickerVisible = !m_o->tickerVisible;
        m_tickerBtn->setText(m_o->tickerVisible ? tr("Masquer le défilement") : tr("Afficher le défilement"));
    });
    connect(m_live, &QCheckBox::toggled, this, [this](bool on) { if (!m_loading) m_o->showLive = on; });
    connect(m_clock, &QCheckBox::toggled, this, [this](bool on) { if (!m_loading) m_o->showClock = on; });
    connect(m_channel, &QLineEdit::textChanged, this, [this](const QString& t) { if (!m_loading) m_o->channelName = t; });
    connect(logo, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, tr("Choisir un logo"), QString(), tr("Images (*.png *.jpg *.jpeg *.webp)"));
        if (!f.isEmpty()) m_o->logoPath = f;
    });
    connect(noLogo, &QPushButton::clicked, this, [this] { m_o->logoPath.clear(); });
    connect(color, &QPushButton::clicked, this, [this] {
        const QColor c = QColorDialog::getColor(m_o->accent, this, tr("Couleur d'accent"));
        if (c.isValid()) m_o->accent = c;
    });
    reload();
}

void OverlayPanel::reload() {
    m_loading = true;
    m_title->setText(m_o->ltTitle);
    m_subtitle->setText(m_o->ltSubtitle);
    m_tickerLabel->setText(m_o->tickerLabel);
    m_tickerText->setText(m_o->tickerText);
    m_speed->setValue(m_o->tickerSpeed);
    m_live->setChecked(m_o->showLive);
    m_clock->setChecked(m_o->showClock);
    m_channel->setText(m_o->channelName);
    m_list->clear();
    for (const auto& r : m_o->rundown) {
        auto* it = new QListWidgetItem(QString("%1 — %2").arg(r.title, r.subtitle), m_list);
        it->setData(Qt::UserRole, r.title);
        it->setData(Qt::UserRole + 1, r.subtitle);
    }
    m_ltBtn->setText(m_o->ltVisible ? tr("Masquer le bandeau") : tr("Afficher le bandeau"));
    m_tickerBtn->setText(m_o->tickerVisible ? tr("Masquer le défilement") : tr("Afficher le défilement"));
    m_loading = false;
}

void OverlayPanel::syncRundown() {
    m_o->rundown.clear();
    for (int i = 0; i < m_list->count(); ++i)
        m_o->rundown.append(promedia::Overlay::RundownItem{m_list->item(i)->data(Qt::UserRole).toString(), m_list->item(i)->data(Qt::UserRole + 1).toString()});
    m_o->rundownIndex = qMin(m_o->rundownIndex, int(m_list->count()) - 1);
}

void OverlayPanel::showEntry(int row) {
    if (row < 0 || row >= m_list->count())
        return;
    m_list->setCurrentRow(row);
    m_o->rundownIndex = row;
    m_title->setText(m_list->item(row)->data(Qt::UserRole).toString());
    m_subtitle->setText(m_list->item(row)->data(Qt::UserRole + 1).toString());
    m_o->ltTitle = m_title->text();
    m_o->ltSubtitle = m_subtitle->text();
    m_o->ltVisible = true;
    m_ltBtn->setText(tr("Masquer le bandeau"));
}

void OverlayPanel::toggleLowerThird() {
    m_o->ltTitle = m_title->text();
    m_o->ltSubtitle = m_subtitle->text();
    m_o->ltVisible = !m_o->ltVisible;
    m_ltBtn->setText(m_o->ltVisible ? tr("Masquer le bandeau") : tr("Afficher le bandeau"));
}
