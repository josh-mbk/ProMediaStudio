#include "ui/MainWindow.h"
#include "audio/AudioMixer.h"
#include "core/Registry.h"
#include "ui/FiltersDialog.h"
#include "ui/MixerPanel.h"
#include "ui/MulticamDialog.h"
#include "ui/MulticamPanel.h"
#include "ui/OverlayPanel.h"
#include "ui/PreviewWidget.h"
#include "ui/PropertiesDialog.h"
#include "ui/SettingsDialog.h"
#include "ui/Theme.h"
#include <QAction>
#include <QFile>
#include <QKeySequence>
#include <QListWidgetItem>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMediaDevices>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QVBoxLayout>
#include <cmath>

using namespace promedia;

namespace {
QString fmtTime(qint64 ms) {
    const qint64 s = ms / 1000;
    return QString("%1:%2:%3").arg(s / 3600, 2, 10, QChar('0')).arg(s / 60 % 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
}
} // namespace

MainWindow::MainWindow() : m_plugins(this) {
    setWindowTitle(tr("ProMedia Studio — par Josué Mumbuku Mpewa"));
    resize(1600, 940);

    m_settings = AppSettings::load();
    m_compositor.setSize({m_settings.canvasWidth, m_settings.canvasHeight});
    m_mixer = new AudioMixer(this);               // détruit après les scènes (enfant de la fenêtre)
    Source::setAudioMixer(m_mixer);

    buildMenus();
    buildUi();
    buildShortcuts();
    m_plugins.loadAll();                          // avant le chargement du projet : types de plugins disponibles
    loadStartupProject();
    ensureDefaultAudio();
    afterProjectLoaded();

    connect(m_mixer, &AudioMixer::audioReady, &m_rec, &FfmpegOutput::pushAudio);
    connect(m_mixer, &AudioMixer::audioReady, &m_stream, &FfmpegOutput::pushAudio);
    connect(&m_rec, &FfmpegOutput::started, this, &MainWindow::updateOutputUi);
    connect(&m_stream, &FfmpegOutput::started, this, &MainWindow::updateOutputUi);
    connect(&m_rec, &FfmpegOutput::finished, this, [this](bool ok, const QString& msg) {
        updateOutputUi();
        if (ok) statusBar()->showMessage(tr("Enregistrement terminé : %1").arg(m_lastRecordPath), 10000);
        else QMessageBox::warning(this, tr("Enregistrement"), msg);
    });
    connect(&m_stream, &FfmpegOutput::finished, this, [this](bool ok, const QString& msg) {
        updateOutputUi();
        if (ok) statusBar()->showMessage(tr("Diffusion terminée."), 10000);
        else QMessageBox::warning(this, tr("Diffusion"), msg);
    });

    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::tick);
    m_timer.start(1000 / qMax(1, m_settings.fps));
    updateOutputUi();
}

MainWindow::~MainWindow() = default;

// ======================= Construction =======================
void MainWindow::buildMenus() {
    QMenu* file = menuBar()->addMenu(tr("&Fichier"));
    file->addAction(tr("&Nouvelle collection"), QKeySequence::New, this, &MainWindow::newProject);
    file->addAction(tr("&Ouvrir…"), QKeySequence::Open, this, &MainWindow::openProject);
    file->addAction(tr("&Enregistrer"), QKeySequence::Save, this, [this] { saveProject(false); });
    file->addAction(tr("Enregistrer &sous…"), QKeySequence::SaveAs, this, [this] { saveProject(true); });
    file->addSeparator();
    file->addAction(tr("&Quitter"), QKeySequence::Quit, this, &QWidget::close);

    QMenu* regie = menuBar()->addMenu(tr("&Régie"));
    regie->addAction(tr("Configurer le multicam…"), this, &MainWindow::openMulticam);
    regie->addSeparator();
    regie->addAction(tr("Transition vers le programme\tEspace"), this, &MainWindow::takeTransition);
    regie->addAction(tr("Coupure\tCtrl+Entrée"), this, &MainWindow::cutNow);

    QMenu* view = menuBar()->addMenu(tr("&Affichage"));
    QSettings s;
    QAction* hc = view->addAction(tr("Contraste élevé"));
    hc->setCheckable(true);
    hc->setChecked(s.value("ui/highContrast", false).toBool());
    connect(hc, &QAction::toggled, this, [](bool on) {
        QSettings st;
        st.setValue("ui/highContrast", on);
        applyTheme(on, st.value("ui/scale", 100).toInt());
    });
    QMenu* size = view->addMenu(tr("Taille de l'interface"));
    auto* group = new QActionGroup(this);
    for (int pct : {100, 125, 150, 175}) {
        QAction* a = size->addAction(QString("%1 %").arg(pct));
        a->setCheckable(true);
        group->addAction(a);
        a->setChecked(s.value("ui/scale", 100).toInt() == pct);
        connect(a, &QAction::triggered, this, [pct] {
            QSettings st;
            st.setValue("ui/scale", pct);
            applyTheme(st.value("ui/highContrast", false).toBool(), pct);
        });
    }

    m_pluginsMenu = menuBar()->addMenu(tr("&Plugins"));
    m_pluginsMenu->addAction(tr("Plugins installés…"), this, [this] {
        QStringList lines;
        for (const auto& p : m_plugins.plugins())
            lines << (p.loaded ? QString("✔ %1 (%2) — %3").arg(p.name, p.version, p.id)
                               : QString("✘ %1 — %2").arg(p.name, p.error));
        if (lines.isEmpty())
            lines << tr("Aucun plugin trouvé.\nDossiers : %1").arg(PluginManager::defaultDirs().join("\n  "));
        QMessageBox::information(this, tr("Plugins"), lines.join('\n'));
    });
    m_pluginsMenu->addSeparator();

    QMenu* help = menuBar()->addMenu(tr("A&ide"));
    help->addAction(tr("À propos de ProMedia Studio"), this, [this] {
        QMessageBox::about(this, tr("ProMedia Studio"),
                           tr("<b>ProMedia Studio %1</b><br>Régie multicam, mixage audio et diffusion en direct.<br><br>"
                              "Fondateur et auteur : <b>Josué Mumbuku Mpewa</b><br>Licence MIT.")
                               .arg(QApplication::applicationVersion()));
    });
}

void MainWindow::buildShortcuts() {
    auto add = [this](const QKeySequence& key, std::function<void()> fn) {
        auto* sc = new QShortcut(key, this);
        sc->setContext(Qt::WindowShortcut);
        connect(sc, &QShortcut::activated, this, [fn] { fn(); });
    };
    for (int i = 0; i < 10; ++i) {                       // 1..9 puis 0 : aperçu de la caméra n
        const Qt::Key key = i < 9 ? static_cast<Qt::Key>(Qt::Key_1 + i) : Qt::Key_0;
        add(QKeySequence(key), [this, i] { selectCamera(i); });
    }
    add(QKeySequence(Qt::Key_Space), [this] { takeTransition(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_Return), [this] { cutNow(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_R), [this] { toggleRecording(); });
}

void MainWindow::buildUi() {
    // ----- centre : APERÇU (modifiable) + PROGRAMME (antenne) -----
    auto* split = new QSplitter(Qt::Horizontal);
    auto makePane = [&](const QString& title, const QString& color, PreviewWidget*& w, bool readOnly) {
        auto* box = new QWidget;
        auto* l = new QVBoxLayout(box);
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(2);
        auto* head = new QLabel(title);
        head->setAlignment(Qt::AlignCenter);
        head->setStyleSheet(QString("background:%1;color:white;font-weight:bold;padding:3px;").arg(color));
        w = new PreviewWidget;
        w->setReadOnly(readOnly);
        w->setAccessibleName(title);
        l->addWidget(head);
        l->addWidget(w, 1);
        split->addWidget(box);
    };
    makePane(tr("APERÇU (PVW) — scène en préparation"), "#1e7a3c", m_preview, false);
    makePane(tr("PROGRAMME (PGM) — à l'antenne"), "#b01e2d", m_program, true);
    setCentralWidget(split);

    connect(m_preview, &PreviewWidget::itemSelected, this, [this](std::shared_ptr<SceneItem> it) {
        QSignalBlocker b(m_itemList);
        m_itemList->setCurrentItem(nullptr);
        if (!it) return;
        for (int i = 0; i < m_itemList->count(); ++i)
            if (m_itemList->item(i)->data(Qt::UserRole).toString() == it->id())
                m_itemList->setCurrentRow(i);
    });

    auto makeDock = [this](const QString& title, QWidget* w, Qt::DockWidgetArea area) {
        auto* d = new QDockWidget(title, this);
        d->setObjectName(title);
        d->setWidget(w);
        addDockWidget(area, d);
        return d;
    };
    auto button = [](const QString& text, const QString& tip = {}) {
        auto* b = new QPushButton(text);
        b->setToolTip(tip);
        b->setAccessibleName(tip.isEmpty() ? text : tip);
        return b;
    };

    // ----- Scènes -----
    auto* scenesBox = new QWidget;
    auto* sl = new QVBoxLayout(scenesBox);
    m_sceneList = new QListWidget;
    m_sceneList->setToolTip(tr("Clic : mettre en aperçu — Double-clic : envoyer à l'antenne"));
    sl->addWidget(m_sceneList);
    auto* sb = new QHBoxLayout;
    auto* sAdd = button("+", tr("Ajouter une scène"));
    auto* sDel = button("−", tr("Supprimer la scène"));
    auto* sRen = button(tr("Renommer"));
    for (auto* b : {sAdd, sDel, sRen}) sb->addWidget(b);
    sl->addLayout(sb);
    makeDock(tr("Scènes"), scenesBox, Qt::LeftDockWidgetArea);
    connect(sAdd, &QPushButton::clicked, this, &MainWindow::addScene);
    connect(sDel, &QPushButton::clicked, this, &MainWindow::removeScene);
    connect(sRen, &QPushButton::clicked, this, &MainWindow::renameScene);
    connect(m_sceneList, &QListWidget::currentRowChanged, this, [this](int row) { setPreview(row); });
    connect(m_sceneList, &QListWidget::itemDoubleClicked, this, [this] { takeTransition(); });

    // ----- Sources / calques -----
    auto* srcBox = new QWidget;
    auto* rl = new QVBoxLayout(srcBox);
    m_itemList = new QListWidget;
    m_itemList->setContextMenuPolicy(Qt::CustomContextMenu);
    rl->addWidget(m_itemList);
    auto* rb = new QHBoxLayout;
    auto* iAdd = button("+", tr("Ajouter une source"));
    auto* iDel = button("−", tr("Retirer la source"));
    auto* iUp = button("▲", tr("Vers l'avant-plan"));
    auto* iDown = button("▼", tr("Vers l'arrière-plan"));
    auto* iProps = button(tr("Propriétés"));
    auto* iFilters = button(tr("Filtres"));
    for (auto* b : {iAdd, iDel, iUp, iDown}) { b->setFixedWidth(34); rb->addWidget(b); }
    rb->addWidget(iProps);
    rb->addWidget(iFilters);
    rl->addLayout(rb);
    makeDock(tr("Sources"), srcBox, Qt::LeftDockWidgetArea);

    connect(iAdd, &QPushButton::clicked, this, [this, iAdd] {
        QMenu menu;
        for (const auto& t : Registry::instance().sourceTypes()) {
            const QString id = t.id;
            menu.addAction(t.name, [this, id] { addSource(id); });
        }
        menu.exec(iAdd->mapToGlobal(QPoint(0, iAdd->height())));
    });
    connect(iDel, &QPushButton::clicked, this, &MainWindow::removeCurrentItem);
    connect(iUp, &QPushButton::clicked, this, [this] { moveCurrentItem(true); });
    connect(iDown, &QPushButton::clicked, this, [this] { moveCurrentItem(false); });
    connect(iProps, &QPushButton::clicked, this, [this] { if (auto it = currentItem()) editProperties(it); });
    connect(iFilters, &QPushButton::clicked, this, [this] { if (auto it = currentItem()) editFilters(it); });
    connect(m_itemList, &QListWidget::itemDoubleClicked, this, [this] { if (auto it = currentItem()) editProperties(it); });
    connect(m_itemList, &QListWidget::customContextMenuRequested, this, &MainWindow::showItemMenu);
    connect(m_itemList, &QListWidget::currentItemChanged, this, [this] { m_preview->setSelected(currentItem()); });
    connect(m_itemList, &QListWidget::itemChanged, this, [this](QListWidgetItem* li) {
        if (Scene* s = m_project.currentScene())
            if (auto it = s->find(li->data(Qt::UserRole).toString()))
                it->visible = (li->checkState() == Qt::Checked);
    });
    auto* delShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), m_itemList);
    delShortcut->setContext(Qt::WidgetShortcut);
    connect(delShortcut, &QShortcut::activated, this, [this] { removeCurrentItem(); });

    // ----- Contrôles + transitions -----
    auto* ctl = new QWidget;
    auto* cl = new QVBoxLayout(ctl);
    auto* trans = new QGroupBox(tr("Régie — transition"));
    auto* tl = new QFormLayout(trans);
    m_transType = new QComboBox;
    for (auto t : Switcher::allTypes())
        m_transType->addItem(Switcher::typeName(t), int(t));
    m_transType->setCurrentIndex(1);   // Fondu
    m_transDur = new QSpinBox;
    m_transDur->setRange(100, 5000);
    m_transDur->setSingleStep(100);
    m_transDur->setSuffix(" ms");
    m_transDur->setValue(500);
    m_takeBtn = button(tr("TRANSITION   (Espace)"), tr("Envoie la scène d'aperçu à l'antenne avec la transition choisie"));
    m_takeBtn->setStyleSheet("background:#b01e2d;color:white;font-weight:bold;");
    m_cutBtn = button(tr("COUPURE   (Ctrl+Entrée)"), tr("Envoie immédiatement la scène d'aperçu à l'antenne"));
    tl->addRow(tr("Type"), m_transType);
    tl->addRow(tr("Durée"), m_transDur);
    tl->addRow(m_takeBtn);
    tl->addRow(m_cutBtn);
    cl->addWidget(trans);
    connect(m_takeBtn, &QPushButton::clicked, this, &MainWindow::takeTransition);
    connect(m_cutBtn, &QPushButton::clicked, this, &MainWindow::cutNow);

    m_streamBtn = button(tr("Démarrer la diffusion"));
    m_recBtn = button(tr("Démarrer l'enregistrement"), tr("Démarrer / arrêter l'enregistrement (Ctrl+R)"));
    m_settingsBtn = button(tr("Paramètres"));
    for (auto* b : {m_streamBtn, m_recBtn, m_settingsBtn}) { b->setMinimumHeight(36); cl->addWidget(b); }
    cl->addStretch();
    auto* ctlDock = makeDock(tr("Contrôles"), ctl, Qt::RightDockWidgetArea);
    connect(m_streamBtn, &QPushButton::clicked, this, &MainWindow::toggleStreaming);
    connect(m_recBtn, &QPushButton::clicked, this, &MainWindow::toggleRecording);
    connect(m_settingsBtn, &QPushButton::clicked, this, [this] { openSettings(); });

    // ----- Habillage & journal (onglet à côté des contrôles) -----
    m_overlayPanel = new OverlayPanel(&m_project.overlay);
    auto* ovDock = makeDock(tr("Habillage & Journal"), m_overlayPanel, Qt::RightDockWidgetArea);
    tabifyDockWidget(ctlDock, ovDock);
    ctlDock->raise();

    // ----- bas : mixeur audio + multicam -----
    auto* mixerDock = makeDock(tr("Mixeur audio"), new MixerPanel(m_mixer), Qt::BottomDockWidgetArea);
    m_multicam = new MulticamPanel;
    auto* mcDock = makeDock(tr("Multicam"), m_multicam, Qt::BottomDockWidgetArea);
    splitDockWidget(mixerDock, mcDock, Qt::Horizontal);
    resizeDocks({mixerDock, mcDock}, {520, 1000}, Qt::Horizontal);
    resizeDocks({mixerDock}, {300}, Qt::Vertical);
    connect(m_multicam, &MulticamPanel::previewRequested, this, [this](int sceneIndex) { setPreview(sceneIndex); });
    connect(m_multicam, &MulticamPanel::takeRequested, this, [this](int sceneIndex) {
        setPreview(sceneIndex);
        takeTransition();
    });
    connect(m_multicam, &MulticamPanel::configureRequested, this, &MainWindow::openMulticam);

    // ----- barre d'état : signature de l'auteur -----
    m_status = new QLabel;
    statusBar()->addPermanentWidget(m_status);
    auto* author = new QLabel(tr("ProMedia Studio — créé par Josué Mumbuku Mpewa"));
    statusBar()->addWidget(author);
}

void MainWindow::loadStartupProject() {
    QString err;
    if (!QFile::exists(autosavePath()) || !m_project.load(autosavePath(), m_mixer, &err))
        m_project.reset();
}

void MainWindow::afterProjectLoaded() {
    m_sw.program = m_project.program;
    m_sw.preview = m_project.current;
    normalizeSwitcher();
    refreshScenes();
    rebuildMulticam();
    applyAudioFollow(m_sw.program);
    m_overlayPanel->reload();
}

void MainWindow::ensureDefaultAudio() {
    for (AudioChannel* ch : m_mixer->channels())
        if (ch->isDeviceInput())
            return;
    const QAudioDevice mic = QMediaDevices::defaultAudioInput();
    if (!mic.isNull())
        m_mixer->addInput(mic, tr("Micro"));
    for (const QAudioDevice& d : QMediaDevices::audioInputs()) {   // son du bureau (si exposé comme entrée)
        const QString n = d.description().toLower();
        if (n.contains("monitor") || n.contains("stereo mix") || n.contains("mixage") || n.contains("loopback")) {
            m_mixer->addInput(d, tr("Audio du bureau"));
            break;
        }
    }
}

// ======================= Scènes et calques =======================
Scene* MainWindow::sceneAt(int index) const {
    return (index >= 0 && index < m_project.scenes.size()) ? m_project.scenes[index].get() : nullptr;
}

void MainWindow::updateSceneMarkers() {
    QSignalBlocker b(m_sceneList);
    for (int i = 0; i < m_sceneList->count() && i < m_project.scenes.size(); ++i) {
        QListWidgetItem* li = m_sceneList->item(i);
        const QString name = m_project.scenes[i]->name;
        if (i == m_sw.program) {
            li->setText(QString("[PGM]  %1").arg(name));
            li->setBackground(QColor(150, 28, 42));
            li->setForeground(Qt::white);
        } else if (i == m_sw.preview) {
            li->setText(QString("[PVW]  %1").arg(name));
            li->setBackground(QColor(28, 110, 58));
            li->setForeground(Qt::white);
        } else {
            li->setText(QString("         %1").arg(name));
            li->setBackground(QBrush());
            li->setForeground(QBrush());
        }
    }
}

void MainWindow::refreshScenes() {
    {
        QSignalBlocker b(m_sceneList);
        m_sceneList->clear();
        for (const auto& s : m_project.scenes)
            m_sceneList->addItem(s->name);
        m_sceneList->setCurrentRow(m_project.current);
    }
    updateSceneMarkers();
    m_preview->setScene(m_project.currentScene());
    refreshItems();
    if (m_multicam)
        m_multicam->setStates(m_sw.program, m_sw.preview);
}

void MainWindow::refreshItems(const QString& selectId) {
    {
        QSignalBlocker b(m_itemList);
        m_itemList->clear();
        if (Scene* s = m_project.currentScene()) {
            for (int i = int(s->items.size()) - 1; i >= 0; --i) {   // avant-plan en haut
                const auto& it = s->items[i];
                auto* li = new QListWidgetItem(it->source()->name() + (it->locked ? tr("  [verrouillé]") : QString()), m_itemList);
                li->setData(Qt::UserRole, it->id());
                li->setFlags(li->flags() | Qt::ItemIsUserCheckable);
                li->setCheckState(it->visible ? Qt::Checked : Qt::Unchecked);
                if (it->id() == selectId)
                    m_itemList->setCurrentItem(li);
            }
        }
    }
    Scene* s = m_project.currentScene();
    m_preview->setSelected(s && !selectId.isEmpty() ? s->find(selectId) : nullptr);
}

std::shared_ptr<SceneItem> MainWindow::currentItem() const {
    Scene* s = m_project.currentScene();
    QListWidgetItem* li = m_itemList->currentItem();
    return (s && li) ? s->find(li->data(Qt::UserRole).toString()) : nullptr;
}

void MainWindow::addScene() {
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Nouvelle scène"), tr("Nom de la scène :"), QLineEdit::Normal,
                                               tr("Scène %1").arg(m_project.scenes.size() + 1), &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    m_project.scenes.append(std::make_shared<Scene>(name.trimmed()));
    if (!m_sw.running()) {
        m_sw.preview = int(m_project.scenes.size()) - 1;
        m_project.current = m_sw.preview;
    }
    refreshScenes();
}

void MainWindow::removeScene() {
    if (m_sw.running()) return;
    if (m_project.scenes.size() <= 1) {
        QMessageBox::information(this, tr("Scènes"), tr("Il doit rester au moins une scène."));
        return;
    }
    const int removed = m_project.current;
    if (QMessageBox::question(this, tr("Supprimer"), tr("Supprimer la scène « %1 » ?").arg(m_project.scenes[removed]->name)) != QMessageBox::Yes)
        return;
    m_preview->setScene(nullptr);
    m_project.scenes.removeAt(removed);
    if (m_sw.program > removed) --m_sw.program;
    m_sw.preview = qMin(removed, int(m_project.scenes.size()) - 1);
    for (auto& slot : m_project.multicam) {
        if (slot.sceneIndex == removed) slot.sceneIndex = -1;
        else if (slot.sceneIndex > removed) --slot.sceneIndex;
    }
    normalizeSwitcher();
    refreshScenes();
    rebuildMulticam();
}

void MainWindow::renameScene() {
    Scene* s = m_project.currentScene();
    if (!s) return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Renommer"), tr("Nom :"), QLineEdit::Normal, s->name, &ok);
    if (ok && !name.trimmed().isEmpty()) {
        s->name = name.trimmed();
        updateSceneMarkers();
    }
}

void MainWindow::addSource(const QString& typeId) {
    Scene* scene = m_project.currentScene();
    if (!scene) return;
    QString typeName;
    for (const auto& t : Registry::instance().sourceTypes())
        if (t.id == typeId) typeName = t.name;

    QString name = typeName;                               // nom unique dans la scène
    for (int n = 2;; ++n) {
        bool taken = false;
        for (const auto& it : scene->items) taken |= (it->source()->name() == name);
        if (!taken) break;
        name = QString("%1 %2").arg(typeName).arg(n);
    }
    auto source = Registry::instance().createSource(typeId, {}, name);
    if (!source) return;
    auto item = std::make_shared<SceneItem>(source);
    scene->add(item);
    refreshItems(item->id());
    if (!editProperties(item)) {                           // annulé : on retire le calque
        scene->remove(item->id());
        refreshItems();
    }
}

bool MainWindow::editProperties(const std::shared_ptr<SceneItem>& item) {
    auto src = item->source();
    PropertiesDialog dlg(tr("Propriétés — %1").arg(src->typeName()), src->propertyDefs(), src->props(), src->name(),
                         [src](const QString& name, const QVariantMap& values) {
                             if (!name.isEmpty()) src->setName(name);
                             src->setProps(values);
                         },
                         this);
    const bool ok = dlg.exec() == QDialog::Accepted;
    refreshItems(item->id());
    return ok;
}

void MainWindow::editFilters(const std::shared_ptr<SceneItem>& item) {
    FiltersDialog dlg(item, this);
    dlg.exec();
}

void MainWindow::removeCurrentItem() {
    auto it = currentItem();
    Scene* s = m_project.currentScene();
    if (!it || !s) return;
    s->remove(it->id());
    refreshItems();
}

void MainWindow::moveCurrentItem(bool up) {
    auto it = currentItem();
    Scene* s = m_project.currentScene();
    if (!it || !s) return;
    up ? s->moveUp(it->id()) : s->moveDown(it->id());
    refreshItems(it->id());
}

void MainWindow::showItemMenu(const QPoint& pos) {
    auto it = currentItem();
    if (!it) return;
    const QSize canvas = m_compositor.size();
    QMenu menu;
    menu.addAction(tr("Propriétés…"), this, [this, it] { editProperties(it); });
    menu.addAction(tr("Filtres…"), this, [this, it] { editFilters(it); });
    menu.addSeparator();
    menu.addAction(tr("Ajuster à l'écran"), this, [=] { it->autoFit = false; it->fitToCanvas(canvas); });
    menu.addAction(tr("Étirer à l'écran"), this, [=] { it->autoFit = false; it->stretchToCanvas(canvas); });
    menu.addAction(tr("Centrer"), this, [=] { it->centerOn(canvas); });
    menu.addAction(tr("Taille d'origine"), this, [=] { it->autoFit = false; it->resetSize(); });
    menu.addAction(tr("Rotation +90°"), this, [=] { it->rotation = std::fmod(it->rotation + 90.0, 360.0); });
    auto* lock = menu.addAction(tr("Verrouiller"), this, [this, it](bool on) { it->locked = on; refreshItems(it->id()); });
    lock->setCheckable(true);
    lock->setChecked(it->locked);
    menu.addSeparator();
    menu.addAction(tr("Monter"), this, [this] { moveCurrentItem(true); });
    menu.addAction(tr("Descendre"), this, [this] { moveCurrentItem(false); });
    menu.addAction(tr("Supprimer"), this, &MainWindow::removeCurrentItem);
    menu.exec(m_itemList->mapToGlobal(pos));
}

// ======================= Régie : aperçu / programme / transitions =======================
void MainWindow::normalizeSwitcher() {
    m_sw.clamp(int(m_project.scenes.size()));
    m_project.program = m_sw.program;
    m_project.current = m_sw.preview;
}

void MainWindow::setPreview(int index) {
    if (index < 0 || index >= m_project.scenes.size())
        return;
    if (m_sw.running()) {                       // pas de changement d'aperçu pendant une transition
        QSignalBlocker b(m_sceneList);
        m_sceneList->setCurrentRow(m_project.current);
        return;
    }
    m_sw.preview = index;
    m_project.current = index;
    {
        QSignalBlocker b(m_sceneList);
        m_sceneList->setCurrentRow(index);
    }
    m_preview->setScene(m_project.currentScene());
    refreshItems();
    updateSceneMarkers();
    m_multicam->setStates(m_sw.program, m_sw.preview);
}

void MainWindow::syncAfterSwitch() {
    m_project.current = m_sw.preview;
    m_project.program = m_sw.program;
    {
        QSignalBlocker b(m_sceneList);
        m_sceneList->setCurrentRow(m_project.current);
    }
    m_preview->setScene(m_project.currentScene());
    refreshItems();
    updateSceneMarkers();
    m_multicam->setStates(m_sw.program, m_sw.preview);
}

void MainWindow::takeTransition() {
    if (m_sw.running())
        return;
    m_sw.type = static_cast<Switcher::Type>(m_transType->currentData().toInt());
    m_sw.durationMs = m_transDur->value();
    const int target = m_sw.preview;
    if (!m_sw.take())
        return;
    applyAudioFollow(target);
    if (!m_sw.running())
        syncAfterSwitch();                      // coupure : échange immédiat
    m_wasRunning = m_sw.running();
}

void MainWindow::cutNow() {
    if (m_sw.running())
        return;
    const int target = m_sw.preview;
    if (m_sw.cut()) {
        applyAudioFollow(target);
        syncAfterSwitch();
    }
}

void MainWindow::selectCamera(int slot) {
    if (slot < 0 || slot >= m_project.multicam.size())
        return;
    setPreview(m_project.multicam[slot].sceneIndex);
}

// ======================= Multicam =======================
AudioChannel* MainWindow::channelForDevice(const QString& hexId) const {
    if (hexId.isEmpty())
        return nullptr;
    for (AudioChannel* ch : m_mixer->channels())
        if (ch->isDeviceInput() &&
            QString::fromLatin1(static_cast<AudioInputChannel*>(ch)->deviceId().toHex()) == hexId)
            return ch;
    return nullptr;
}

void MainWindow::rebuildMulticam() {
    m_slotAudio.clear();
    for (const auto& slot : m_project.multicam)
        m_slotAudio.append(QPointer<AudioChannel>(channelForDevice(slot.audio)));
    m_multicam->rebuild(m_project.multicam, m_project.scenes, m_slotAudio);
    m_multicam->setStates(m_sw.program, m_sw.preview);
}

void MainWindow::applyAudioFollow(int sceneIndex) {
    if (!m_project.audioFollowsVideo)
        return;
    int active = -1;
    for (int i = 0; i < m_project.multicam.size(); ++i)
        if (m_project.multicam[i].sceneIndex == sceneIndex)
            active = i;
    if (active < 0)
        return;                                 // scène hors multicam : l'audio ne change pas
    AudioChannel* on = active < m_slotAudio.size() ? m_slotAudio[active].data() : nullptr;
    for (const auto& p : std::as_const(m_slotAudio))
        if (p)
            p->setMuted(p.data() != on);
}

void MainWindow::openMulticam() {
    MulticamDialog dlg(m_project.multicam, m_project.audioFollowsVideo, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    applyMulticam(dlg.selectedSlots(), dlg.audioFollows(), dlg.createMultiview());
}

void MainWindow::applyMulticam(const QList<MulticamSlot>& camSlots, bool audioFollows, bool multiview) {
    if (m_sw.running())
        m_sw.clamp(int(m_project.scenes.size()));
    // Mémorise les scènes actuellement à l'antenne / en aperçu : les indices vont changer.
    const std::shared_ptr<Scene> oldProgram = m_project.scenes.value(m_sw.program);
    const std::shared_ptr<Scene> oldPreview = m_project.scenes.value(m_sw.preview);
    m_preview->setScene(nullptr);
    for (int i = int(m_project.scenes.size()) - 1; i >= 0; --i)     // retire les anciennes scènes générées
        if (m_project.scenes[i]->generated)
            m_project.scenes.removeAt(i);
    if (m_project.scenes.isEmpty())
        m_project.scenes.append(std::make_shared<Scene>(tr("Scène 1")));

    QList<MulticamSlot> out;
    QList<std::shared_ptr<Source>> sources;
    for (const MulticamSlot& slot : camSlots) {
        auto src = Registry::instance().createSource("camera", {{"device", slot.camera}}, slot.label);
        if (!src)
            continue;
        auto scene = std::make_shared<Scene>(slot.label);
        scene->generated = true;
        auto item = std::make_shared<SceneItem>(src);
        item->autoFit = true;
        scene->add(item);
        MulticamSlot s = slot;
        s.sceneIndex = int(m_project.scenes.size());
        m_project.scenes.append(scene);
        out.append(s);
        sources.append(src);
    }

    if (multiview && sources.size() > 1) {      // grille de toutes les caméras
        auto scene = std::make_shared<Scene>(tr("MULTIVUE"));
        scene->generated = true;
        const int n = int(sources.size());
        const int cols = int(std::ceil(std::sqrt(double(n))));
        const int rows = (n + cols - 1) / cols;
        const QSize cv = m_compositor.size();
        const double cw = cv.width() / double(cols), ch = cv.height() / double(rows);
        for (int i = 0; i < n; ++i) {
            auto it = std::make_shared<SceneItem>(sources[i]);
            it->sized = true;
            it->x = (i % cols) * cw + 2;
            it->y = (i / cols) * ch + 2;
            it->w = cw - 4;
            it->h = ch - 4;
            scene->add(it);
        }
        m_project.scenes.append(scene);
    }

    for (const MulticamSlot& s : out) {          // crée les entrées audio liées si besoin
        if (s.audio.isEmpty() || channelForDevice(s.audio))
            continue;
        for (const QAudioDevice& d : QMediaDevices::audioInputs())
            if (QString::fromLatin1(d.id().toHex()) == s.audio) {
                m_mixer->addInput(d, s.label + tr(" (audio)"));
                break;
            }
    }

    m_project.multicam = out;
    m_project.audioFollowsVideo = audioFollows;
    auto keptIndex = [this](const std::shared_ptr<Scene>& s) {   // -1 si la scène a été supprimée (générée)
        return (s && !s->generated) ? int(m_project.scenes.indexOf(s)) : -1;
    };
    const int keepProgram = keptIndex(oldProgram), keepPreview = keptIndex(oldPreview);
    if (!out.isEmpty()) {
        if (keepProgram >= 0) {                    // une scène « normale » est à l'antenne : on n'y touche pas
            m_sw.program = keepProgram;
            m_sw.preview = out[0].sceneIndex;
        } else {
            m_sw.program = out[0].sceneIndex;
            m_sw.preview = out.size() > 1 ? out[1].sceneIndex : out[0].sceneIndex;
        }
    } else {
        m_sw.program = keepProgram >= 0 ? keepProgram : 0;
        m_sw.preview = keepPreview >= 0 ? keepPreview : m_sw.program;
    }
    normalizeSwitcher();
    refreshScenes();
    rebuildMulticam();
    applyAudioFollow(m_sw.program);
    statusBar()->showMessage(tr("Multicam configuré : %1 caméra(s)").arg(out.size()), 6000);
}

// ======================= Projet =======================
QString MainWindow::autosavePath() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/autosave.json";
}

void MainWindow::newProject() {
    if (QMessageBox::question(this, tr("Nouvelle collection"), tr("Remplacer la collection actuelle par une collection vide ?")) != QMessageBox::Yes)
        return;
    m_preview->setScene(nullptr);
    m_project.reset();
    m_projectPath.clear();
    afterProjectLoaded();
}

void MainWindow::openProject() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Ouvrir une collection"), QString(), tr("Projet ProMedia (*.json)"));
    if (path.isEmpty()) return;
    m_preview->setScene(nullptr);
    QString err;
    if (!m_project.load(path, m_mixer, &err)) {
        QMessageBox::warning(this, tr("Ouvrir"), err);
        m_project.reset();
    } else {
        m_projectPath = path;
    }
    afterProjectLoaded();
}

bool MainWindow::saveProject(bool saveAs) {
    QString path = m_projectPath;
    if (saveAs || path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, tr("Enregistrer la collection"), "promedia-collection.json", tr("Projet ProMedia (*.json)"));
        if (path.isEmpty()) return false;
    }
    QString err;
    if (!m_project.save(path, m_mixer, &err)) {
        QMessageBox::warning(this, tr("Enregistrer"), err);
        return false;
    }
    m_projectPath = path;
    statusBar()->showMessage(tr("Collection enregistrée : %1").arg(path), 5000);
    return true;
}

// ======================= Sorties =======================
FfmpegOutput::Config MainWindow::baseConfig() const {
    FfmpegOutput::Config c;
    c.ffmpegPath = m_settings.ffmpegPath;
    c.width = m_settings.canvasWidth;
    c.height = m_settings.canvasHeight;
    c.fps = m_settings.fps;
    c.videoBitrateKbps = m_settings.videoBitrateKbps;
    c.audioBitrateKbps = m_settings.audioBitrateKbps;
    c.encoder = m_settings.encoder;
    c.preset = m_settings.preset;
    return c;
}

void MainWindow::toggleRecording() {
    if (m_rec.isActive()) {
        m_rec.stop();
        updateOutputUi();
        return;
    }
    FfmpegOutput::Config c = baseConfig();
    const bool mp4 = m_settings.recordFormat == "mp4";
    c.format = mp4 ? "mp4" : "matroska";
    c.target = QDir(m_settings.recordDir).filePath(
        QString("ProMediaStudio_%1.%2").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss"), mp4 ? "mp4" : "mkv"));
    QString err;
    if (!m_rec.start(c, &err)) {
        QMessageBox::warning(this, tr("Enregistrement"), err);
        return;
    }
    m_lastRecordPath = c.target;
    updateOutputUi();
}

void MainWindow::toggleStreaming() {
    if (m_stream.isActive()) {
        m_stream.stop();
        updateOutputUi();
        return;
    }
    const QString url = m_settings.streamUrl.trimmed();
    if (url.isEmpty()) {
        QMessageBox::information(this, tr("Diffusion"), tr("Renseignez d'abord l'URL du serveur dans Paramètres > Stream."));
        openSettings(2);
        return;
    }
    FfmpegOutput::Config c = baseConfig();
    c.lowLatency = true;
    if (url.startsWith("srt://")) {
        c.format = "mpegts";
        c.target = url;
    } else if (url.startsWith("rtmp://") || url.startsWith("rtmps://")) {
        c.format = "flv";
        c.target = m_settings.streamKey.isEmpty() ? url : (url.endsWith('/') ? url : url + "/") + m_settings.streamKey;
    } else {
        QMessageBox::warning(this, tr("Diffusion"), tr("Protocole non pris en charge. Utilisez rtmp://, rtmps:// ou srt://."));
        return;
    }
    QString err;
    if (!m_stream.start(c, &err)) {
        QMessageBox::warning(this, tr("Diffusion"), err);
        return;
    }
    updateOutputUi();
}

void MainWindow::updateOutputUi() {
    auto label = [](FfmpegOutput::State s, const QString& idle, const QString& live) {
        switch (s) {
        case FfmpegOutput::State::Idle: return idle;
        case FfmpegOutput::State::Starting: return QObject::tr("Démarrage…");
        case FfmpegOutput::State::Live: return live;
        case FfmpegOutput::State::Stopping: return QObject::tr("Finalisation…");
        }
        return idle;
    };
    m_recBtn->setText(label(m_rec.state(), tr("Démarrer l'enregistrement"), tr("Arrêter l'enregistrement")));
    m_streamBtn->setText(label(m_stream.state(), tr("Démarrer la diffusion"), tr("Arrêter la diffusion")));
    m_recBtn->setEnabled(m_rec.state() == FfmpegOutput::State::Idle || m_rec.state() == FfmpegOutput::State::Live);
    m_streamBtn->setEnabled(m_stream.state() == FfmpegOutput::State::Idle || m_stream.state() == FfmpegOutput::State::Live);
    m_settingsBtn->setEnabled(!m_rec.isActive() && !m_stream.isActive());   // la vidéo ne peut pas changer en cours de route
}

void MainWindow::openSettings(int tab) {
    SettingsDialog dlg(m_settings, m_rec.isActive() || m_stream.isActive(), tab, [this] { openMulticam(); }, this);
    if (dlg.exec() != QDialog::Accepted) return;
    m_settings = dlg.result();
    m_settings.save();
    applySettings();
}

void MainWindow::applySettings() {
    m_compositor.setSize({m_settings.canvasWidth, m_settings.canvasHeight});
    m_timer.setInterval(1000 / qMax(1, m_settings.fps));
}

// ======================= Boucle de rendu =======================
void MainWindow::tick() {
    const QImage pvwImg = m_compositor.render(sceneAt(m_sw.preview));
    QImage pgm;
    const Switcher::State st = m_sw.update();
    if (st.running) {
        const QImage from = m_compositor.render(sceneAt(st.from));
        const QImage to = (st.to == m_sw.preview) ? pvwImg : m_compositor.render(sceneAt(st.to));
        pgm = Switcher::blend(st.type, from, to, st.t);
    } else {
        pgm = (m_sw.program == m_sw.preview) ? pvwImg : m_compositor.render(sceneAt(m_sw.program));
    }
    m_project.overlay.paint(pgm);                 // habillage : visible à l'antenne, en enregistrement et en stream

    m_preview->setFrame(pvwImg);
    m_program->setFrame(pgm);
    m_rec.pushVideoFrame(pgm);
    m_stream.pushVideoFrame(pgm);

    if (m_wasRunning && !m_sw.running())          // la transition vient de se terminer
        syncAfterSwitch();
    m_wasRunning = m_sw.running();

    QStringList parts{tr("%1×%2 @ %3 fps").arg(m_settings.canvasWidth).arg(m_settings.canvasHeight).arg(m_settings.fps)};
    if (Scene* pg = sceneAt(m_sw.program))
        parts << tr("PGM : %1").arg(pg->name);
    if (m_rec.state() == FfmpegOutput::State::Live)
        parts << tr("● REC %1").arg(fmtTime(m_rec.elapsedMs()));
    if (m_stream.state() == FfmpegOutput::State::Live)
        parts << tr("● LIVE %1").arg(fmtTime(m_stream.elapsedMs()));
    const int dropped = m_rec.droppedFrames() + m_stream.droppedFrames();
    if (dropped > 0)
        parts << tr("images perdues : %1").arg(dropped);
    m_status->setText(parts.join("   |   "));
}

// ======================= Plugins (PluginHost) =======================
void MainWindow::addMenuAction(const QString& menu, const QString& text, std::function<void()> callback) {
    QMenu*& m = m_pluginMenus[menu];
    if (!m)
        m = m_pluginsMenu->addMenu(menu);
    QAction* a = m->addAction(text);
    connect(a, &QAction::triggered, this, [callback] { callback(); });
}

void MainWindow::showMessage(const QString& title, const QString& text) {
    QMessageBox::information(this, title, text);
}

// ======================= Fermeture =======================
void MainWindow::closeEvent(QCloseEvent* e) {
    if ((m_rec.isActive() || m_stream.isActive()) &&
        QMessageBox::question(this, tr("Quitter"), tr("Un enregistrement ou une diffusion est en cours. Arrêter et quitter ?")) != QMessageBox::Yes) {
        e->ignore();
        return;
    }
    m_timer.stop();
    m_rec.stopBlocking();      // finalise proprement le fichier
    m_stream.stopBlocking();
    m_project.program = m_sw.program;
    m_project.current = m_sw.preview;
    m_project.save(autosavePath(), m_mixer);
    m_settings.save();
    e->accept();
}
