#pragma once
#include "audio/AudioChannel.h"
#include "core/Project.h"
#include <QPointer>
#include <QTimer>
#include <QWidget>
#include <memory>

class QGridLayout;

/// Vignette d'une caméra : image en direct, numéro, nom, niveau audio, bordure rouge (antenne) / verte (aperçu).
class CameraTile : public QWidget {
    Q_OBJECT
public:
    CameraTile(int number, const QString& label, int sceneIndex, std::weak_ptr<promedia::Scene> scene,
               QPointer<promedia::AudioChannel> audio, QWidget* parent = nullptr);
    int sceneIndex() const { return m_sceneIndex; }
    void setState(bool program, bool preview) { m_program = program; m_preview = preview; update(); }
    QSize sizeHint() const override { return {200, 130}; }

signals:
    void clicked(int sceneIndex);
    void doubleClicked(int sceneIndex);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;

private:
    int m_number, m_sceneIndex;
    QString m_label;
    std::weak_ptr<promedia::Scene> m_scene;
    QPointer<promedia::AudioChannel> m_audio;
    bool m_program = false, m_preview = false;
    float m_l = 0, m_r = 0;
};

/// Mur de caméras façon régie : un clic = aperçu, double-clic = à l'antenne.
class MulticamPanel : public QWidget {
    Q_OBJECT
public:
    explicit MulticamPanel(QWidget* parent = nullptr);
    void rebuild(const QList<promedia::MulticamSlot>& camSlots, const QList<std::shared_ptr<promedia::Scene>>& scenes,
                 const QList<QPointer<promedia::AudioChannel>>& audio);
    void setStates(int programScene, int previewScene);

signals:
    void previewRequested(int sceneIndex);
    void takeRequested(int sceneIndex);
    void configureRequested();

private:
    QWidget* m_holder;
    QGridLayout* m_grid;
    QTimer m_timer;
    int m_program = -1, m_preview = -1;
};
