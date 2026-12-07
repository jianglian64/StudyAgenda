#pragma once
#include "schedule.h"
#include "widgets.h"
#include <array>

class QLineEdit;
class QTimeEdit;
class QSpinBox;
class QPlainTextEdit;
class QDateEdit;
class QComboBox;
class QCheckBox;
class QLabel;
class QPushButton;

namespace agenda {
class Editor : public FrostedDialog {
    Q_OBJECT
public:
    Editor(const Plan &plan, QDate effectiveDate, bool editing, bool onlyThis, QWidget *parent = nullptr);
    Plan plan() const;
private:
    Plan original_;
    QLineEdit *title_;
    QTimeEdit *time_;
    QSpinBox *duration_;
    QLabel *rangePreview_;
    QPlainTextEdit *notes_;
    QDateEdit *start_;
    QDateEdit *end_;
    QCheckBox *hasEnd_;
    QComboBox *repeat_;
    std::array<QPushButton *, 7> days_{};
    QLabel *error_;
    void updateRangePreview();
};
} // namespace agenda
