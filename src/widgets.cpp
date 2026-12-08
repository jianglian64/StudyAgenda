#include "widgets.h"
#include "theme.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QShowEvent>
#include <QTextCharFormat>
#include <QToolButton>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif
#endif

namespace agenda {

QString repeatSummary(const Plan &plan) {
    if (plan.weekdays == 127) return QStringLiteral("每天重复");
    static const QStringList names{
        QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"),
        QStringLiteral("四"), QStringLiteral("五"), QStringLiteral("六"), QStringLiteral("日")
    };
    QStringList selected;
    for (int i = 0; i < 7; ++i) {
        if (plan.weekdays & (1 << i)) selected.append(names[i]);
    }
    return QStringLiteral("每周") + selected.join(QStringLiteral("、"));
}

// ============================================================================
// FrostedDialog: Windows 11 Native DWM Acrylic + Warm Translucent Paper Tint
// ============================================================================
FrostedDialog::FrostedDialog(QWidget *parent) : QDialog(parent) {
    setObjectName("frostedDialog");
    setStyleSheet(theme::appStyleSheet());
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName().compare(QStringLiteral("windows"), Qt::CaseInsensitive) == 0) {
        setAttribute(Qt::WA_TranslucentBackground, true);
    }
#endif
}

void FrostedDialog::applyNativeBackdrop() {
#ifdef Q_OS_WIN
    if (backdropApplied_) return;
    if (QGuiApplication::platformName().compare(QStringLiteral("windows"), Qt::CaseInsensitive) != 0) return;

    const auto hwnd = reinterpret_cast<HWND>(winId());
    if (!hwnd) return;

    BOOL compositionEnabled = FALSE;
    if (FAILED(DwmIsCompositionEnabled(&compositionEnabled)) || !compositionEnabled) return;

    // Light-mode frosted backdrop
    const BOOL darkMode = FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkMode, sizeof(darkMode));

    // Native rounded corners (DWMWCP_ROUND = 2)
    const DWORD corner = 2;
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

    // Extend glass frame into entire client area so Acrylic shows behind translucent paint
    const MARGINS margins{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    // Request Windows 11 native Acrylic backdrop (DWMSBT_TRANSIENTWINDOW = 3)
    const DWORD backdrop = 3;
    const HRESULT hr = DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
    frostedActive_ = SUCCEEDED(hr);
    backdropApplied_ = true;
#endif
}

void FrostedDialog::prepareBackdrop() {
    applyNativeBackdrop();
}

void FrostedDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    applyNativeBackdrop();
    update();
}

void FrostedDialog::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        event->ignore();
        return;
    }
    QDialog::keyPressEvent(event);
}

void FrostedDialog::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    if (frostedActive_) {
        // Warm translucent paper wash over live DWM Acrylic blur
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), QColor(247, 243, 236, 186));
    } else {
        p.fillRect(rect(), theme::kCanvas);
    }
}

// ============================================================================
// PaperCalendar: Custom-painted Warm Paper Calendar with Scheduled-Date Dots
// ============================================================================
PaperCalendar::PaperCalendar(Store &store, QWidget *parent)
    : QCalendarWidget(parent), store_(store) {
    setFirstDayOfWeek(Qt::Monday);
    setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    setHorizontalHeaderFormat(QCalendarWidget::ShortDayNames);
    setGridVisible(false);
    setFocusPolicy(Qt::NoFocus);
    for (auto *view : findChildren<QAbstractItemView *>()) view->setFocusPolicy(Qt::NoFocus);
    for (auto *btn : findChildren<QToolButton *>()) btn->setFocusPolicy(Qt::NoFocus);

    QTextCharFormat headerFmt;
    headerFmt.setForeground(theme::kTextSecondary);
    headerFmt.setBackground(theme::kSurface);
    headerFmt.setFontWeight(QFont::Medium);
    setHeaderTextFormat(headerFmt);

    QTextCharFormat weekdayFmt;
    weekdayFmt.setForeground(theme::kTextPrimary);
    setWeekdayTextFormat(Qt::Monday, weekdayFmt);
    setWeekdayTextFormat(Qt::Tuesday, weekdayFmt);
    setWeekdayTextFormat(Qt::Wednesday, weekdayFmt);
    setWeekdayTextFormat(Qt::Thursday, weekdayFmt);
    setWeekdayTextFormat(Qt::Friday, weekdayFmt);

    QTextCharFormat weekendFmt;
    weekendFmt.setForeground(QColor("#8C5A3C"));
    setWeekdayTextFormat(Qt::Saturday, weekendFmt);
    setWeekdayTextFormat(Qt::Sunday, weekendFmt);

    connect(this, &QCalendarWidget::currentPageChanged, this, [this](int, int) {
        refreshMarks();
    });

    // Replace Qt's default green circular month arrows with clean warm typographic chevrons
    if (auto *prev = findChild<QToolButton *>("qt_calendar_prevmonth")) {
        prev->setIcon(QIcon());
        prev->setText(QStringLiteral("‹"));
        prev->setFixedSize(28, 28);
        prev->setStyleSheet("font-size:18px;font-weight:600;color:#6B645B;");
    }
    if (auto *next = findChild<QToolButton *>("qt_calendar_nextmonth")) {
        next->setIcon(QIcon());
        next->setText(QStringLiteral("›"));
        next->setFixedSize(28, 28);
        next->setStyleSheet("font-size:18px;font-weight:600;color:#6B645B;");
    }

    refreshMarks();
}

void PaperCalendar::refreshMarks() {
    markedDates_.clear();
    const QDate first(yearShown(), monthShown(), 1);
    if (!first.isValid()) return;
    // Cover the visible 6-week grid around the current month
    const QDate start = first.addDays(-7);
    const QDate end = first.addMonths(1).addDays(14);
    try {
        for (QDate d = start; d <= end; d = d.addDays(1)) {
            if (!store_.sessions(d).isEmpty()) markedDates_.insert(d);
        }
    } catch (...) {
        // Ignore transient store errors during paint prep
    }
    updateCells();
}

void PaperCalendar::paintCell(QPainter *painter, const QRect &rect, QDate date) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Warm paper cell background
    painter->fillRect(rect, theme::kSurface);

    const bool isSelected = (date == selectedDate());
    const bool isToday = (date == QDate::currentDate());
    const bool inMonth = (date.month() == monthShown() && date.year() == yearShown());
    const bool isWeekend = (date.dayOfWeek() == 6 || date.dayOfWeek() == 7);
    const bool hasSessions = markedDates_.contains(date);

    const QRectF pillRect = QRectF(rect).adjusted(3.0, 2.0, -3.0, -2.0);
    if (isSelected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(theme::kAccent);
        painter->drawRoundedRect(pillRect, 8.0, 8.0);
    } else if (isToday) {
        painter->setPen(QPen(theme::kAccent, 1.4));
        painter->setBrush(theme::kAccentSoft);
        painter->drawRoundedRect(pillRect, 8.0, 8.0);
    }

    // Date number
    QFont font = painter->font();
    font.setPixelSize(13);
    font.setWeight((isSelected || isToday) ? QFont::DemiBold : QFont::Normal);
    painter->setFont(font);

    if (isSelected) {
        painter->setPen(theme::kSurface);
    } else if (!inMonth) {
        painter->setPen(QColor("#C8C0B4"));
    } else if (isToday) {
        painter->setPen(theme::kAccent);
    } else if (isWeekend) {
        painter->setPen(QColor("#8C5A3C"));
    } else {
        painter->setPen(theme::kTextPrimary);
    }

    const QRectF textRect = pillRect.adjusted(0, -2, 0, hasSessions ? -6 : 0);
    painter->drawText(textRect, Qt::AlignCenter, QString::number(date.day()));

    // Subtle indicator dot when this date has scheduled sessions
    if (hasSessions) {
        painter->setPen(Qt::NoPen);
        if (isSelected) {
            painter->setBrush(QColor("#F7E5D4"));
        } else if (inMonth) {
            painter->setBrush(theme::kAccent);
        } else {
            painter->setBrush(QColor("#D5CBB8"));
        }
        const QPointF dotCenter(pillRect.center().x(), pillRect.bottom() - 5.0);
        painter->drawEllipse(dotCenter, 2.2, 2.2);
    }

    painter->restore();
}

// ============================================================================
// SessionCard: Independent Warm Paper Card for a Single Study Session
// ============================================================================
SessionCard::SessionCard(const Session &session, bool isNext, bool isActive, bool editable, QWidget *parent)
    : QFrame(parent), session_(session), editable_(editable) {
    const bool highlighted = isActive || isNext;
    setProperty("sessionCard", true);
    setProperty("isNext", highlighted);
    setProperty("cardMuted", session.status != Status::Pending);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    setCursor(editable ? Qt::PointingHandCursor : Qt::ArrowCursor);

    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(14, 14, 16, 14);
    outer->setSpacing(14);

    // Left vertical status accent strip
    auto *accentBar = new QFrame;
    accentBar->setFixedWidth(4);
    QString barColor = QStringLiteral("#DFC5A8");
    if (highlighted) barColor = QStringLiteral("#B86B35");
    else if (session.status == Status::Completed) barColor = QStringLiteral("#3D6B52");
    else if (session.status == Status::Skipped) barColor = QStringLiteral("#C8C0B4");
    accentBar->setStyleSheet(QStringLiteral("background-color:%1;border:none;border-radius:2px;").arg(barColor));
    outer->addWidget(accentBar);

    // Time column
    auto *timeCol = new QVBoxLayout;
    timeCol->setContentsMargins(0, 0, 0, 0);
    timeCol->setSpacing(5);

    auto *timeLabel = new QLabel(timeRange(session.plan));
    QString timeColor = QStringLiteral("#2E2A25");
    if (highlighted) timeColor = QStringLiteral("#B86B35");
    else if (session.status != Status::Pending) timeColor = QStringLiteral("#8D857B");
    timeLabel->setStyleSheet(QStringLiteral("font-size:14px;font-weight:600;color:%1;background:transparent;").arg(timeColor));
    timeCol->addWidget(timeLabel);

    auto *durLabel = new QLabel(QStringLiteral("%1 分钟").arg(session.plan.duration));
    durLabel->setStyleSheet(QStringLiteral(
        "font-size:11px;font-weight:500;color:#6B645B;background:#EFEAE0;"
        "border-radius:6px;padding:2px 7px;"));
    durLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    timeCol->addWidget(durLabel);
    timeCol->addStretch();

    auto *timeWrap = new QWidget;
    timeWrap->setStyleSheet("background:transparent;");
    timeWrap->setMinimumWidth(118);
    timeWrap->setLayout(timeCol);
    outer->addWidget(timeWrap);

    // Middle content column (title, badge, notes, recurrence)
    auto *contentCol = new QVBoxLayout;
    contentCol->setContentsMargins(0, 0, 0, 0);
    contentCol->setSpacing(4);

    auto *titleRow = new QHBoxLayout;
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(8);

    auto *titleLabel = new QLabel(session.plan.title);
    titleLabel->setObjectName("cardTitle");
    titleLabel->setWordWrap(true);
    QFont titleFont = titleLabel->font();
    titleFont.setPixelSize(15);
    titleFont.setWeight(QFont::DemiBold);
    if (session.status != Status::Pending) titleFont.setStrikeOut(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet(QStringLiteral("color:%1;background:transparent;")
        .arg(session.status == Status::Pending ? QStringLiteral("#2E2A25") : QStringLiteral("#8B8379")));
    titleRow->addWidget(titleLabel, 1);

    if (isActive || isNext) {
        auto *stateBadge = new QLabel(isActive ? QStringLiteral("进行中") : QStringLiteral("下一项"));
        stateBadge->setStyleSheet(isActive
            ? QStringLiteral(
                "font-size:11px;font-weight:600;color:#FFFDF9;background:#B86B35;"
                "border:1px solid #A05A29;border-radius:9px;padding:2px 8px;")
            : QStringLiteral(
                "font-size:11px;font-weight:600;color:#A05A29;background:#F5E2D0;"
                "border:1px solid #E8C9AE;border-radius:9px;padding:2px 8px;"));
        stateBadge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        titleRow->addWidget(stateBadge);
    }
    contentCol->addLayout(titleRow);

    if (!session.plan.notes.isEmpty()) {
        auto *notesLabel = new QLabel(session.plan.notes);
        notesLabel->setWordWrap(true);
        notesLabel->setStyleSheet(QStringLiteral("font-size:13px;color:#6B645B;background:transparent;"));
        contentCol->addWidget(notesLabel);
    }

    auto *metaLabel = new QLabel(repeatSummary(session.plan));
    metaLabel->setStyleSheet(QStringLiteral("font-size:11px;color:#9A9185;background:transparent;"));
    contentCol->addWidget(metaLabel);
    outer->addLayout(contentCol, 1);

    // Right actions column (status selector + inline edit/delete)
    auto *actionCol = new QVBoxLayout;
    actionCol->setContentsMargins(0, 0, 0, 0);
    actionCol->setSpacing(6);
    actionCol->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto *statusCombo = new QComboBox;
    statusCombo->setObjectName(QString("status_%1").arg(session.plan.id));
    statusCombo->addItems({QStringLiteral("待学习"), QStringLiteral("已完成"), QStringLiteral("已跳过")});
    statusCombo->setCurrentIndex(static_cast<int>(session.status));
    statusCombo->setFixedWidth(98);
    statusCombo->setCursor(Qt::PointingHandCursor);
    statusCombo->setFocusPolicy(Qt::NoFocus);
    const char *role = session.status == Status::Completed ? "completed"
        : (session.status == Status::Skipped ? "skipped" : "pending");
    statusCombo->setProperty("statusRole", role);
    connect(statusCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        emit statusChanged(session_, static_cast<Status>(index));
    });
    actionCol->addWidget(statusCombo, 0, Qt::AlignRight);

    auto *btnRow = new QHBoxLayout;
    btnRow->setContentsMargins(0, 0, 0, 0);
    btnRow->setSpacing(2);
    if (editable) {
        auto *editBtn = new QPushButton(QStringLiteral("编辑"));
        editBtn->setObjectName(QString("edit_%1").arg(session.plan.id));
        editBtn->setProperty("ghost", true);
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setFocusPolicy(Qt::NoFocus);
        connect(editBtn, &QPushButton::clicked, this, [this] { emit editRequested(session_); });

        auto *delBtn = new QPushButton(QStringLiteral("删除"));
        delBtn->setObjectName(QString("delete_%1").arg(session.plan.id));
        delBtn->setProperty("dangerGhost", true);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setFocusPolicy(Qt::NoFocus);
        connect(delBtn, &QPushButton::clicked, this, [this] { emit deleteRequested(session_); });

        btnRow->addWidget(editBtn);
        btnRow->addWidget(delBtn);
    } else {
        auto *histLabel = new QLabel(QStringLiteral("历史记录 · 可改状态"));
        histLabel->setStyleSheet(QStringLiteral("font-size:11px;color:#9A9185;background:transparent;padding-right:4px;"));
        btnRow->addWidget(histLabel);
    }
    actionCol->addLayout(btnRow);
    outer->addLayout(actionCol);
}

void SessionCard::mouseDoubleClickEvent(QMouseEvent *event) {
    if (editable_ && event->button() == Qt::LeftButton) {
        emit editRequested(session_);
    }
    QFrame::mouseDoubleClickEvent(event);
}

// ============================================================================
// ScopeDialog: Frosted Glass Dialog for "Only This" vs "This and Future"
// ============================================================================
ScopeDialog::ScopeDialog(bool deleting, QWidget *parent) : FrostedDialog(parent) {
    setWindowTitle(deleting ? QStringLiteral("删除学习安排") : QStringLiteral("选择修改范围"));
    setMinimumWidth(410);
    setModal(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(14);

    auto *heading = new QLabel(deleting ? QStringLiteral("要删除哪些安排？") : QStringLiteral("要修改哪些安排？"));
    heading->setStyleSheet("font-size:17px;font-weight:600;color:#2E2A25;background:transparent;");
    layout->addWidget(heading);

    auto *desc = new QLabel(deleting
        ? QStringLiteral("请选择删除范围。删除后无法撤销，之前的历史记录会继续保留。")
        : QStringLiteral("请选择本次修改的影响范围。历史记录不会被改动。"));
    desc->setWordWrap(true);
    desc->setStyleSheet("font-size:13px;color:#6B645B;background:transparent;");
    layout->addWidget(desc);

    auto makeOption = [&](const QString &title, const QString &subtitle, Scope scope, const QString &objName) {
        auto *btn = new QPushButton;
        btn->setObjectName(objName);
        btn->setProperty("scopeCard", true);
        if (deleting) btn->setProperty("dangerScope", true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setAutoDefault(false);
        btn->setText(title + QStringLiteral("\n") + subtitle);
        btn->setMinimumHeight(62);
        connect(btn, &QPushButton::clicked, this, [this, scope] {
            choice_ = scope;
            accept();
        });
        return btn;
    };

    layout->addWidget(makeOption(
        QStringLiteral("仅本次"),
        deleting ? QStringLiteral("仅移除这一天的安排，不影响其他日期的重复计划")
                 : QStringLiteral("仅修改这一天的标题、时间、时长和备注"),
        Scope::OnlyThis,
        QStringLiteral("scopeOnlyThis")));

    layout->addWidget(makeOption(
        QStringLiteral("本次及以后"),
        deleting ? QStringLiteral("停止这一天及之后的重复安排，保留此前的历史记录")
                 : QStringLiteral("从这一天起应用新计划，保留此前的历史记录"),
        Scope::ThisAndFuture,
        QStringLiteral("scopeThisAndFuture")));

    auto *footer = new QHBoxLayout;
    footer->addStretch();
    auto *cancel = new QPushButton(QStringLiteral("取消"));
    cancel->setFocusPolicy(Qt::NoFocus);
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    footer->addWidget(cancel);
    layout->addLayout(footer);
}

std::optional<Scope> ScopeDialog::choose(bool deleting, QWidget *parent) {
    ScopeDialog dialog(deleting, parent);
    if (dialog.exec() == QDialog::Accepted) return dialog.choice_;
    return std::nullopt;
}

// ============================================================================
// NoticeDialog: Frosted Glass Alert Dialog
// ============================================================================
NoticeDialog::NoticeDialog(const QString &title, const QString &message, QWidget *parent)
    : FrostedDialog(parent) {
    setWindowTitle(title);
    setMinimumWidth(380);
    setModal(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(14);

    auto *heading = new QLabel(title);
    heading->setStyleSheet("font-size:16px;font-weight:600;color:#B44335;background:transparent;");
    layout->addWidget(heading);

    auto *card = new QFrame;
    card->setProperty("glassCard", true);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 12, 14, 12);
    auto *body = new QLabel(message);
    body->setWordWrap(true);
    body->setStyleSheet("font-size:13px;color:#2E2A25;background:transparent;");
    cardLayout->addWidget(body);
    layout->addWidget(card);

    auto *footer = new QHBoxLayout;
    footer->addStretch();
    auto *ok = new QPushButton(QStringLiteral("我知道了"));
    ok->setProperty("primary", true);
    ok->setFocusPolicy(Qt::NoFocus);
    ok->setAutoDefault(false);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    footer->addWidget(ok);
    layout->addLayout(footer);
}

void NoticeDialog::showError(const QString &title, const QString &message, QWidget *parent) {
    NoticeDialog dialog(title, message, parent);
    dialog.exec();
}

} // namespace agenda
