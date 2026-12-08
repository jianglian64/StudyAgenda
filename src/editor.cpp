#include "editor.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace agenda {

namespace {
QLabel *fieldLabel(const QString &text) {
    auto *label = new QLabel(text);
    label->setStyleSheet("font-size:12px;font-weight:600;color:#6B645B;background:transparent;");
    return label;
}
} // namespace

Editor::Editor(const Plan &plan, QDate effectiveDate, bool editing, bool onlyThis, QWidget *parent)
    : FrostedDialog(parent), original_(plan) {
    setWindowTitle(editing ? QStringLiteral("编辑学习安排") : QStringLiteral("新建学习计划"));
    setMinimumWidth(520);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(14);

    // Header
    auto *header = new QLabel(editing ? QStringLiteral("编辑学习安排") : QStringLiteral("新建学习计划"));
    header->setStyleSheet("font-size:18px;font-weight:600;color:#2E2A25;background:transparent;");
    root->addWidget(header);

    if (editing) {
        auto *hint = new QLabel(onlyThis
            ? QStringLiteral("仅修改所选日期的标题、时间、时长和备注，不影响其他日期。")
            : QStringLiteral("从所选日期起应用新的重复计划；之前的历史记录保留，未来单次修改将被清除。"));
        hint->setWordWrap(true);
        hint->setStyleSheet(
            "font-size:12px;color:#8C5A3C;background:rgba(249, 239, 230, 210);"
            "border:1px solid #E8C9AE;border-radius:9px;padding:8px 12px;");
        root->addWidget(hint);
    }

    // Section 1: Title & Notes
    auto *basicCard = new QFrame;
    basicCard->setProperty("glassCard", true);
    auto *basicLayout = new QVBoxLayout(basicCard);
    basicLayout->setContentsMargins(16, 14, 16, 14);
    basicLayout->setSpacing(8);

    basicLayout->addWidget(fieldLabel(QStringLiteral("学习标题")));
    title_ = new QLineEdit(plan.title);
    title_->setObjectName("planTitle");
    title_->setMaxLength(120);
    title_->setPlaceholderText(QStringLiteral("例如：学习英语、阅读专业书、算法练习"));
    title_->setMinimumHeight(36);
    basicLayout->addWidget(title_);

    basicLayout->addSpacing(4);
    basicLayout->addWidget(fieldLabel(QStringLiteral("备注（可选）")));
    notes_ = new QPlainTextEdit(plan.notes);
    notes_->setObjectName("planNotes");
    notes_->setPlaceholderText(QStringLiteral("可填写学习章节、目标或资料说明…"));
    notes_->setFixedHeight(74);
    basicLayout->addWidget(notes_);
    root->addWidget(basicCard);

    // Section 2: Time & Duration
    auto *timeCard = new QFrame;
    timeCard->setProperty("glassCard", true);
    auto *timeLayout = new QVBoxLayout(timeCard);
    timeLayout->setContentsMargins(16, 14, 16, 14);
    timeLayout->setSpacing(10);

    auto *timeTop = new QHBoxLayout;
    timeTop->setSpacing(12);

    auto *startCol = new QVBoxLayout;
    startCol->setSpacing(5);
    startCol->addWidget(fieldLabel(QStringLiteral("开始时间")));
    time_ = new QTimeEdit(plan.time);
    time_->setObjectName("planTime");
    time_->setDisplayFormat("HH:mm");
    time_->setMinimumHeight(34);
    startCol->addWidget(time_);
    timeTop->addLayout(startCol, 1);

    auto *durCol = new QVBoxLayout;
    durCol->setSpacing(5);
    durCol->addWidget(fieldLabel(QStringLiteral("持续时长")));
    duration_ = new QSpinBox;
    duration_->setObjectName("planDuration");
    duration_->setRange(1, 1440);
    duration_->setSuffix(QStringLiteral(" 分钟"));
    duration_->setValue(plan.duration);
    duration_->setMinimumHeight(34);
    durCol->addWidget(duration_);
    timeTop->addLayout(durCol, 1);

    auto *previewCol = new QVBoxLayout;
    previewCol->setSpacing(5);
    previewCol->addWidget(fieldLabel(QStringLiteral("预计时段")));
    rangePreview_ = new QLabel;
    rangePreview_->setAlignment(Qt::AlignCenter);
    rangePreview_->setMinimumHeight(34);
    rangePreview_->setStyleSheet(
        "font-size:13px;font-weight:600;color:#A05A29;"
        "background:rgba(249, 239, 230, 220);border:1px solid #E8C9AE;"
        "border-radius:9px;padding:4px 10px;");
    previewCol->addWidget(rangePreview_);
    timeTop->addLayout(previewCol, 1);
    timeLayout->addLayout(timeTop);

    // Quick duration preset chips
    auto *chipRow = new QHBoxLayout;
    chipRow->setSpacing(8);
    auto *chipHint = new QLabel(QStringLiteral("快捷时长"));
    chipHint->setStyleSheet("font-size:12px;color:#9A9185;background:transparent;");
    chipRow->addWidget(chipHint);

    QVector<QPair<int, QPushButton *>> presetButtons;
    for (int mins : {15, 30, 45, 60, 90}) {
        auto *chip = new QPushButton(QStringLiteral("%1 分钟").arg(mins));
        chip->setProperty("chip", true);
        chip->setCheckable(true);
        chip->setChecked(plan.duration == mins);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setFocusPolicy(Qt::NoFocus);
        chip->setAutoDefault(false);
        connect(chip, &QPushButton::clicked, this, [this, mins] {
            duration_->setValue(mins);
        });
        chipRow->addWidget(chip);
        presetButtons.append({mins, chip});
    }
    chipRow->addStretch();
    timeLayout->addLayout(chipRow);
    root->addWidget(timeCard);

    connect(time_, &QTimeEdit::timeChanged, this, &Editor::updateRangePreview);
    connect(duration_, &QSpinBox::valueChanged, this, [this, presetButtons](int val) {
        for (const auto &entry : presetButtons) {
            entry.second->setChecked(entry.first == val);
        }
        updateRangePreview();
    });
    updateRangePreview();

    // Section 3: Recurrence & Effective Dates
    auto *ruleCard = new QFrame;
    ruleCard->setProperty("glassCard", true);
    auto *ruleLayout = new QVBoxLayout(ruleCard);
    ruleLayout->setContentsMargins(16, 14, 16, 14);
    ruleLayout->setSpacing(10);

    auto *ruleTop = new QHBoxLayout;
    ruleTop->setSpacing(12);

    auto *effCol = new QVBoxLayout;
    effCol->setSpacing(5);
    effCol->addWidget(fieldLabel(QStringLiteral("生效日期")));
    start_ = new QDateEdit(editing ? effectiveDate : qMax(plan.start, QDate::currentDate()));
    start_->setObjectName("planStart");
    start_->setCalendarPopup(false);
    start_->setDisplayFormat("yyyy-MM-dd");
    start_->setMinimumDate(QDate::currentDate());
    start_->setEnabled(!editing);
    start_->setMinimumHeight(34);
    effCol->addWidget(start_);
    ruleTop->addLayout(effCol, 1);

    auto *repCol = new QVBoxLayout;
    repCol->setSpacing(5);
    repCol->addWidget(fieldLabel(QStringLiteral("重复频率")));
    repeat_ = new QComboBox;
    repeat_->setObjectName("planRepeat");
    repeat_->addItems({QStringLiteral("每天"), QStringLiteral("每周指定星期")});
    repeat_->setCurrentIndex(plan.weekdays == 127 ? 0 : 1);
    repeat_->setEnabled(!onlyThis);
    repeat_->setMinimumHeight(34);
    repeat_->setFocusPolicy(Qt::NoFocus);
    repCol->addWidget(repeat_);
    ruleTop->addLayout(repCol, 1);
    ruleLayout->addLayout(ruleTop);

    // Capsule weekday toggles
    auto *weekWrap = new QWidget;
    weekWrap->setObjectName("weekWrap");
    weekWrap->setStyleSheet("QWidget#weekWrap { background: transparent; }");
    auto *weekLayout = new QHBoxLayout(weekWrap);
    weekLayout->setContentsMargins(0, 2, 0, 2);
    weekLayout->setSpacing(8);
    auto *weekLabel = fieldLabel(QStringLiteral("重复星期"));
    weekLayout->addWidget(weekLabel);
    const QStringList labels{
        QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"), QStringLiteral("四"),
        QStringLiteral("五"), QStringLiteral("六"), QStringLiteral("日")
    };
    const bool presetWeekly = (plan.weekdays != 127);
    for (int i = 0; i < 7; ++i) {
        days_[i] = new QPushButton(labels[i]);
        days_[i]->setObjectName(QStringLiteral("weekday_%1").arg(i));
        days_[i]->setProperty("dayPill", true);
        days_[i]->setCheckable(true);
        days_[i]->setChecked(presetWeekly && ((plan.weekdays & (1 << i)) != 0));
        days_[i]->setCursor(Qt::PointingHandCursor);
        days_[i]->setFocusPolicy(Qt::NoFocus);
        days_[i]->setAutoDefault(false);
        weekLayout->addWidget(days_[i]);
    }
    weekLayout->addStretch();
    weekWrap->setEnabled(!onlyThis && repeat_->currentIndex() == 1);
    weekWrap->setVisible(repeat_->currentIndex() == 1);
    connect(repeat_, &QComboBox::currentIndexChanged, weekWrap, [weekWrap, onlyThis](int index) {
        const bool weekly = (index == 1);
        weekWrap->setVisible(weekly);
        weekWrap->setEnabled(!onlyThis && weekly);
    });
    ruleLayout->addWidget(weekWrap);

    // Optional end date
    auto *endRow = new QHBoxLayout;
    endRow->setSpacing(10);
    hasEnd_ = new QCheckBox(QStringLiteral("设置结束日期（含当天）"));
    hasEnd_->setChecked(plan.end.isValid());
    hasEnd_->setEnabled(!onlyThis);
    hasEnd_->setFocusPolicy(Qt::NoFocus);
    endRow->addWidget(hasEnd_);

    end_ = new QDateEdit(plan.end.isValid() ? plan.end : start_->date().addMonths(1));
    end_->setObjectName("planEnd");
    end_->setCalendarPopup(false);
    end_->setDisplayFormat("yyyy-MM-dd");
    end_->setEnabled(!onlyThis && hasEnd_->isChecked());
    end_->setMinimumHeight(32);
    connect(hasEnd_, &QCheckBox::toggled, end_, [this, onlyThis](bool checked) {
        end_->setEnabled(!onlyThis && checked);
    });
    endRow->addWidget(end_, 1);
    ruleLayout->addLayout(endRow);
    root->addWidget(ruleCard);

    // Validation error banner
    error_ = new QLabel;
    error_->setObjectName("validationError");
    error_->setWordWrap(true);
    error_->setStyleSheet(
        "font-size:12px;font-weight:500;color:#B44335;background:rgba(251, 236, 233, 230);"
        "border:1px solid #EBC5BF;border-radius:8px;padding:8px 12px;");
    error_->hide();
    root->addWidget(error_);

    // Action buttons
    auto *footer = new QHBoxLayout;
    footer->setSpacing(10);
    footer->addStretch();

    auto *cancelBtn = new QPushButton(QStringLiteral("取消"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setFocusPolicy(Qt::NoFocus);
    cancelBtn->setAutoDefault(false);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    footer->addWidget(cancelBtn);

    auto *saveBtn = new QPushButton(QStringLiteral("保存计划"));
    saveBtn->setObjectName("savePlan");
    saveBtn->setProperty("primary", true);
    saveBtn->setFocusPolicy(Qt::NoFocus);
    saveBtn->setAutoDefault(false);
    saveBtn->setCursor(Qt::PointingHandCursor);
    connect(saveBtn, &QPushButton::clicked, this, [this] {
        const auto err = validationError(this->plan());
        if (!err.isEmpty()) {
            error_->setText(err);
            error_->show();
            return;
        }
        error_->hide();
        accept();
    });
    footer->addWidget(saveBtn);
    root->addLayout(footer);

    title_->setFocus();
}

void Editor::updateRangePreview() {
    Plan preview;
    preview.time = time_->time();
    preview.duration = duration_->value();
    rangePreview_->setText(timeRange(preview));
}

Plan Editor::plan() const {
    Plan p = original_;
    p.title = title_->text().trimmed();
    p.time = time_->time();
    p.duration = duration_->value();
    p.notes = notes_->toPlainText().trimmed();
    p.start = start_->date();
    p.end = hasEnd_->isChecked() ? end_->date() : QDate();
    p.weekdays = 127;
    if (repeat_->currentIndex() == 1) {
        p.weekdays = 0;
        for (int i = 0; i < 7; ++i) {
            if (days_[i]->isChecked()) p.weekdays |= 1 << i;
        }
    }
    return p;
}

} // namespace agenda
