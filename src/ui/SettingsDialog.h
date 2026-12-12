#pragma once
#include "core/AppSettings.h"
#include <QDialog>
#include <functional>

class QComboBox;
class QLineEdit;
class QSpinBox;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(const promedia::AppSettings& settings, bool videoLocked, int tab, std::function<void()> openMulticam,
                   QWidget* parent = nullptr);
    promedia::AppSettings result() const;

private:
    promedia::AppSettings m_s;
    QComboBox *m_res, *m_fps, *m_encoder, *m_preset, *m_format;
    QSpinBox *m_vbr, *m_abr;
    QLineEdit *m_dir, *m_ffmpeg, *m_url, *m_key;
};
