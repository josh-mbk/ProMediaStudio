#pragma once
#include "core/Project.h"
#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

/// Configuration du multicam : de 1 à 16 caméras, avec pour chacune un nom et une entrée audio liée.
class MulticamDialog : public QDialog {
    Q_OBJECT
public:
    MulticamDialog(const QList<promedia::MulticamSlot>& camSlots, bool audioFollows, QWidget* parent = nullptr);

    /// Emplacements ayant une caméra choisie.
    QList<promedia::MulticamSlot> selectedSlots() const;
    bool audioFollows() const;
    bool createMultiview() const;

private:
    struct Row {
        QWidget* box = nullptr;
        QLineEdit* label = nullptr;
        QComboBox* camera = nullptr;
        QComboBox* audio = nullptr;
    };
    void updateVisibleRows();

    QSpinBox* m_count;
    QCheckBox *m_follow, *m_multiview;
    QList<Row> m_rows;
};
