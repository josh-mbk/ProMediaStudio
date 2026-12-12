#pragma once
#include "core/Export.h"
#include "core/Source.h"
#include "sources/VideoSinkSource.h"
#include <QAudioBufferOutput>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QMediaPlayer>
#include <QScreenCapture>
#include <QWindowCapture>
#include <memory>

namespace promedia {

/// Couleur unie (utile comme fond).
class PROMEDIA_EXPORT ColorSource : public Source {
    Q_OBJECT
public:
    QString typeId() const override { return "color"; }
    QString typeName() const override { return tr("Couleur unie"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
};

/// Image statique (PNG, JPG, BMP, WebP...).
class PROMEDIA_EXPORT ImageSource : public Source {
    Q_OBJECT
public:
    QString typeId() const override { return "image"; }
    QString typeName() const override { return tr("Image"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
};

/// Texte rendu en image (police, taille, couleurs, fond).
class PROMEDIA_EXPORT TextSource : public Source {
    Q_OBJECT
public:
    QString typeId() const override { return "text"; }
    QString typeName() const override { return tr("Texte"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
};

/// Capture d'un écran entier (QScreenCapture).
class PROMEDIA_EXPORT ScreenCaptureSource : public VideoSinkSource {
    Q_OBJECT
public:
    ScreenCaptureSource();
    ~ScreenCaptureSource() override;
    QString typeId() const override { return "screen"; }
    QString typeName() const override { return tr("Capture d'écran"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
private:
    QMediaCaptureSession m_session;
    QScreenCapture m_capture;
};

/// Capture d'une fenêtre d'application (QWindowCapture).
class PROMEDIA_EXPORT WindowCaptureSource : public VideoSinkSource {
    Q_OBJECT
public:
    WindowCaptureSource();
    ~WindowCaptureSource() override;
    QString typeId() const override { return "window"; }
    QString typeName() const override { return tr("Capture de fenêtre"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
private:
    QMediaCaptureSession m_session;
    QWindowCapture m_capture;
};

/// Webcam / caméra / carte d'acquisition vue comme une caméra.
class PROMEDIA_EXPORT CameraSource : public VideoSinkSource {
    Q_OBJECT
public:
    CameraSource();
    ~CameraSource() override;
    QString typeId() const override { return "camera"; }
    QString typeName() const override { return tr("Caméra / Webcam"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
private:
    QMediaCaptureSession m_session;
    std::unique_ptr<QCamera> m_camera;
};

/// Fichier vidéo ou audio. Le son est envoyé dans le mixeur (canal dédié).
class PROMEDIA_EXPORT MediaSource : public VideoSinkSource {
    Q_OBJECT
public:
    MediaSource();
    ~MediaSource() override;
    QString typeId() const override { return "media"; }
    QString typeName() const override { return tr("Vidéo / Média"); }
    PropertyDefs propertyDefs() const override;
protected:
    void propsChanged() override;
private:
    QMediaPlayer m_player;
    QAudioBufferOutput* m_audioOut = nullptr;
    QString m_loadedFile;
};

} // namespace promedia
