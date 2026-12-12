#pragma once
#include "core/AppSettings.h"
#include "core/Compositor.h"
#include "core/Project.h"
#include "core/Switcher.h"
#include "output/FfmpegOutput.h"
#include "plugin/PluginManager.h"
#include <QMainWindow>
#include <QMap>
#include <QPointer>
#include <QTimer>

class MulticamPanel;
class OverlayPanel;
class PreviewWidget;
class QComboBox;
class QLabel;
class QListWidget;
class QMenu;
class QPushButton;
class QSpinBox;
namespace promedia { class AudioChannel; class AudioMixer; }

class MainWindow : public QMainWindow, public promedia::PluginHost {
    Q_OBJECT
public:
    MainWindow();
    ~MainWindow() override;

    // PluginHost
    void addMenuAction(const QString& menu, const QString& text, std::function<void()> callback) override;
    void showMessage(const QString& title, const QString& text) override;

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    // construction
    void buildMenus();
    void buildUi();
    void buildShortcuts();
    void loadStartupProject();
    void ensureDefaultAudio();
    void afterProjectLoaded();

    // scènes, calques
    promedia::Scene* sceneAt(int index) const;
    void refreshScenes();
    void updateSceneMarkers();
    void refreshItems(const QString& selectId = {});
    std::shared_ptr<promedia::SceneItem> currentItem() const;
    void addScene();
    void removeScene();
    void renameScene();
    void addSource(const QString& typeId);
    bool editProperties(const std::shared_ptr<promedia::SceneItem>& item);
    void editFilters(const std::shared_ptr<promedia::SceneItem>& item);
    void removeCurrentItem();
    void moveCurrentItem(bool up);
    void showItemMenu(const QPoint& pos);

    // régie (aperçu / programme / transitions)
    void setPreview(int index);
    void takeTransition();
    void cutNow();
    void selectCamera(int slot);
    void syncAfterSwitch();
    void normalizeSwitcher();

    // multicam
    void openMulticam();
    void applyMulticam(const QList<promedia::MulticamSlot>& camSlots, bool audioFollows, bool multiview);
    void rebuildMulticam();
    void applyAudioFollow(int sceneIndex);
    promedia::AudioChannel* channelForDevice(const QString& hexId) const;

    // projet
    void newProject();
    void openProject();
    bool saveProject(bool saveAs);
    QString autosavePath() const;

    // sorties
    promedia::FfmpegOutput::Config baseConfig() const;
    void toggleRecording();
    void toggleStreaming();
    void updateOutputUi();
    void openSettings(int tab = 0);
    void applySettings();

    void tick();

    promedia::AppSettings m_settings;
    promedia::AudioMixer* m_mixer = nullptr;
    promedia::Compositor m_compositor;
    promedia::PluginManager m_plugins;
    promedia::Project m_project;
    promedia::Switcher m_sw;
    promedia::FfmpegOutput m_rec, m_stream;

    PreviewWidget *m_preview = nullptr, *m_program = nullptr;
    MulticamPanel* m_multicam = nullptr;
    OverlayPanel* m_overlayPanel = nullptr;
    QListWidget *m_sceneList = nullptr, *m_itemList = nullptr;
    QPushButton *m_recBtn = nullptr, *m_streamBtn = nullptr, *m_settingsBtn = nullptr;
    QPushButton *m_takeBtn = nullptr, *m_cutBtn = nullptr;
    QComboBox* m_transType = nullptr;
    QSpinBox* m_transDur = nullptr;
    QLabel* m_status = nullptr;
    QMenu* m_pluginsMenu = nullptr;
    QMap<QString, QMenu*> m_pluginMenus;
    QList<QPointer<promedia::AudioChannel>> m_slotAudio;
    QTimer m_timer;
    bool m_wasRunning = false;
    QString m_projectPath, m_lastRecordPath;
};
