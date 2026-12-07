#include "window.h"
#include "editor.h"
#include "theme.h"
#include "widgets.h"
#include <QApplication>
#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#endif

namespace agenda {

namespace {
QString formatCountdown(const Plan &plan, QTime now) {
    const int startSecs = now.secsTo(plan.time);
    const int endSecs = startSecs + plan.duration * 60;
    if (startSecs <= 0 && endSecs > 0) return QStringLiteral("正在进行中");
    if (startSecs <= 0) return QString();
    const int mins = (startSecs + 59) / 60;
    if (mins <= 1) return QStringLiteral("即将开始");
    if (mins < 60) return QStringLiteral("约 %1 分钟后").arg(mins);
    const int hours = mins / 60;
    const int rem = mins % 60;
    if (rem == 0) return QStringLiteral("约 %1 小时后").arg(hours);
    return QStringLiteral("约 %1 小时 %2 分钟后").arg(hours).arg(rem);
}
} // namespace

Window::Window(Store &store, bool background, QWidget *parent)
    : QMainWindow(parent), store_(store), reminder_(store), background_(background) {
    setWindowTitle(QStringLiteral("StudyAgenda · 学习日程"));
    setWindowIcon(theme::appIcon());
    setStyleSheet(theme::appStyleSheet());
    resize(1100, 700);
    setMinimumSize(900, 560);

    auto *root = new QWidget;
    root->setObjectName("rootCanvas");
    setCentralWidget(root);

    auto *mainLayout = new QHBoxLayout(root);
    mainLayout->setContentsMargins(24, 22, 24, 20);
    mainLayout->setSpacing(22);

    // ========================================================================
    // Left Sidebar: Warm Paper Calendar + Daily Progress + Subtle Hint
    // ========================================================================
    auto *sideWidget = new QWidget;
    sideWidget->setFixedWidth(316);
    sideWidget->setStyleSheet("background:transparent;");
    auto *side = new QVBoxLayout(sideWidget);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(14);

    // Calendar card
    auto *calCard = new QFrame;
    calCard->setProperty("surfaceCard", true);
    auto *calLayout = new QVBoxLayout(calCard);
    calLayout->setContentsMargins(12, 12, 12, 12);
    calendar_ = new PaperCalendar(store_);
    calendar_->setObjectName("calendar");
    calendar_->setMinimumHeight(258);
    calLayout->addWidget(calendar_);
    side->addWidget(calCard);

    // Daily Progress card
    auto *progCard = new QFrame;
    progCard->setProperty("surfaceCard", true);
    auto *progLayout = new QVBoxLayout(progCard);
    progLayout->setContentsMargins(16, 14, 16, 14);
    progLayout->setSpacing(10);

    auto *progHeader = new QHBoxLayout;
    auto *progTitle = new QLabel(QStringLiteral("当日进度"));
    progTitle->setStyleSheet("font-size:13px;font-weight:600;color:#2E2A25;background:transparent;");
    progressSummary_ = new QLabel(QStringLiteral("0 / 0"));
    progressSummary_->setStyleSheet("font-size:13px;font-weight:600;color:#3D6B52;background:transparent;");
    progHeader->addWidget(progTitle);
    progHeader->addStretch();
    progHeader->addWidget(progressSummary_);
    progLayout->addLayout(progHeader);

    progressBar_ = new QProgressBar;
    progressBar_->setTextVisible(false);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setFixedHeight(8);
    progLayout->addWidget(progressBar_);

    progressDetail_ = new QLabel(QStringLiteral("暂无学习安排"));
    progressDetail_->setStyleSheet("font-size:12px;color:#6B645B;background:transparent;");
    progLayout->addWidget(progressDetail_);
    side->addWidget(progCard);

    // Minimalist footer hint
    auto *hint = new QLabel(QStringLiteral("按当地时间准时发送 Windows 通知。\n关闭窗口后继续在托盘运行，右键托盘可退出。"));
    hint->setWordWrap(true);
    hint->setStyleSheet("font-size:12px;color:#9A9185;padding:4px 6px;background:transparent;line-height:1.4;");
    side->addWidget(hint);
    side->addStretch();
    mainLayout->addWidget(sideWidget);

    // ========================================================================
    // Right Main Area: Top Bar + Next Session Hero Card + Card-Stream Agenda
    // ========================================================================
    auto *content = new QVBoxLayout;
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(16);

    // Top bar
    auto *top = new QHBoxLayout;
    top->setSpacing(10);

    dateLabel_ = new QLabel;
    dateLabel_->setStyleSheet("font-size:22px;font-weight:600;color:#2E2A25;background:transparent;");
    top->addWidget(dateLabel_);
    top->addStretch();

    auto *prevBtn = new QPushButton(QStringLiteral("‹"));
    prevBtn->setObjectName("prevDay");
    prevBtn->setProperty("navBtn", true);
    prevBtn->setToolTip(QStringLiteral("前一天"));
    prevBtn->setFixedWidth(34);
    prevBtn->setCursor(Qt::PointingHandCursor);
    connect(prevBtn, &QPushButton::clicked, this, [this] {
        calendar_->setSelectedDate(selectedDate().addDays(-1));
    });
    top->addWidget(prevBtn);

    auto *todayBtn = new QPushButton(QStringLiteral("今天"));
    todayBtn->setObjectName("today");
    todayBtn->setProperty("navBtn", true);
    todayBtn->setCursor(Qt::PointingHandCursor);
    connect(todayBtn, &QPushButton::clicked, this, [this] {
        calendar_->setSelectedDate(QDate::currentDate());
    });
    top->addWidget(todayBtn);

    auto *nextBtn = new QPushButton(QStringLiteral("›"));
    nextBtn->setObjectName("nextDay");
    nextBtn->setProperty("navBtn", true);
    nextBtn->setToolTip(QStringLiteral("后一天"));
    nextBtn->setFixedWidth(34);
    nextBtn->setCursor(Qt::PointingHandCursor);
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        calendar_->setSelectedDate(selectedDate().addDays(1));
    });
    top->addWidget(nextBtn);

    top->addSpacing(4);

    auto *createBtn = new QPushButton(QStringLiteral("＋ 新建计划"));
    createBtn->setObjectName("newPlan");
    createBtn->setProperty("primary", true);
    createBtn->setCursor(Qt::PointingHandCursor);
    connect(createBtn, &QPushButton::clicked, this, &Window::createPlan);
    top->addWidget(createBtn);
    content->addLayout(top);

    // Next Session Hero Card
    auto *nextCard = new QFrame;
    nextCard->setObjectName("nextSessionCard");
    auto *nextOuter = new QHBoxLayout(nextCard);
    nextOuter->setContentsMargins(16, 13, 16, 13);
    nextOuter->setSpacing(12);

    auto *nextStrip = new QFrame;
    nextStrip->setFixedWidth(4);
    nextStrip->setStyleSheet("background-color:#B86B35;border:none;border-radius:2px;");
    nextOuter->addWidget(nextStrip);

    auto *nextBody = new QVBoxLayout;
    nextBody->setSpacing(3);
    nextBadge_ = new QLabel(QStringLiteral("下一项学习"));
    nextBadge_->setStyleSheet("font-size:11px;font-weight:600;color:#A05A29;background:transparent;");
    next_ = new QLabel;
    next_->setObjectName("nextSession");
    next_->setWordWrap(true);
    next_->setStyleSheet("font-size:15px;font-weight:600;color:#2E2A25;background:transparent;");
    nextBody->addWidget(nextBadge_);
    nextBody->addWidget(next_);
    nextOuter->addLayout(nextBody, 1);

    countdown_ = new QLabel;
    countdown_->setStyleSheet(
        "font-size:12px;font-weight:600;color:#A05A29;background:#FFFDF9;"
        "border:1px solid #E8C9AE;border-radius:11px;padding:4px 10px;");
    countdown_->hide();
    nextOuter->addWidget(countdown_, 0, Qt::AlignVCenter);
    content->addWidget(nextCard);

    // Empty state card (replaces scroll area when no sessions)
    emptyCard_ = new QFrame;
    emptyCard_->setObjectName("emptyAgendaCard");
    auto *emptyLayout = new QVBoxLayout(emptyCard_);
    emptyLayout->setContentsMargins(32, 48, 32, 48);
    emptyLayout->setSpacing(10);
    emptyLayout->setAlignment(Qt::AlignCenter);

    auto *emptyTitle = new QLabel(QStringLiteral("这一天还没有学习安排"));
    emptyTitle->setObjectName("emptyAgenda");
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyTitle->setStyleSheet("font-size:16px;font-weight:600;color:#2E2A25;background:transparent;");
    emptyLayout->addWidget(emptyTitle);

    auto *emptySub = new QLabel(QStringLiteral("为自己安排一段专注时间吧，支持每天或每周指定星期重复。"));
    emptySub->setAlignment(Qt::AlignCenter);
    emptySub->setWordWrap(true);
    emptySub->setStyleSheet("font-size:13px;color:#6B645B;background:transparent;");
    emptyLayout->addWidget(emptySub);

    emptyLayout->addSpacing(8);
    auto *emptyCta = new QPushButton(QStringLiteral("＋ 新建学习计划"));
    emptyCta->setProperty("primary", true);
    emptyCta->setCursor(Qt::PointingHandCursor);
    connect(emptyCta, &QPushButton::clicked, this, &Window::createPlan);
    emptyLayout->addWidget(emptyCta, 0, Qt::AlignCenter);
    content->addWidget(emptyCard_, 1);

    // Card-Stream Scroll Area
    scrollArea_ = new QScrollArea;
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    agendaList_ = new QWidget;
    agendaList_->setObjectName("agendaList");
    agendaLayout_ = new QVBoxLayout(agendaList_);
    agendaLayout_->setContentsMargins(2, 2, 6, 8);
    agendaLayout_->setSpacing(12);
    agendaLayout_->setAlignment(Qt::AlignTop);
    agendaLayout_->addStretch();

    scrollArea_->setWidget(agendaList_);
    content->addWidget(scrollArea_, 1);

    mainLayout->addLayout(content, 1);

    connect(calendar_, &QCalendarWidget::selectionChanged, this, &Window::refresh);

    // ========================================================================
    // System Tray & Reminder Timers (unchanged core behavior)
    // ========================================================================
    tray_ = new QSystemTrayIcon(windowIcon(), this);
    tray_->setToolTip(QStringLiteral("StudyAgenda · 学习日程"));
    auto *menu = new QMenu(this);
    menu->setStyleSheet(theme::appStyleSheet());
    menu->addAction(QStringLiteral("打开今天的日程"), this, [this] { openDate(QDate::currentDate()); });
    menu->addSeparator();
    menu->addAction(QStringLiteral("退出 StudyAgenda"), qApp, &QApplication::quit);
    tray_->setContextMenu(menu);
    connect(tray_, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            openDate(QDate::currentDate());
        }
    });
    connect(tray_, &QSystemTrayIcon::messageClicked, this, [this] { openDate(notificationDate_); });
    if (background_ && QSystemTrayIcon::isSystemTrayAvailable()) tray_->show();

    elapsed_.start();
    if (background_) {
        // Create the native window even for --hidden startup, so Windows power
        // and time-change broadcasts can reset the reminder baseline.
        (void)winId();
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &Window::tick);
        timer->start(1000);
        auto *refreshTimer = new QTimer(this);
        connect(refreshTimer, &QTimer::timeout, this, &Window::refresh);
        refreshTimer->start(30000);
        // Establish a baseline immediately so startup never catches up missed reminders.
        reminder_.poll(QDateTime::currentDateTimeUtc(), elapsed_.elapsed(), QTimeZone::systemTimeZone());
    }
    refresh();
}

QDate Window::selectedDate() const { return calendar_->selectedDate(); }
bool Window::trayVisible() const { return tray_->isVisible(); }

void Window::openDate(QDate date) {
    calendar_->setSelectedDate(date.isValid() ? date : QDate::currentDate());
    refresh();
    showNormal();
    raise();
    activateWindow();
}

void Window::showError(const std::exception &error) {
    NoticeDialog::showError(QStringLiteral("StudyAgenda"), QString::fromUtf8(error.what()), this);
}

void Window::clearCards() {
    while (agendaLayout_->count() > 0) {
        auto *item = agendaLayout_->takeAt(0);
        if (auto *widget = item->widget()) {
            widget->setParent(nullptr);
            widget->deleteLater();
        }
        delete item;
    }
}

void Window::refresh() {
    try {
        const QDate currentDay = selectedDate();
        const QDate today = QDate::currentDate();
        sessions_ = store_.sessions(currentDay);
        dateLabel_->setText(QLocale(QLocale::Chinese, QLocale::China)
            .toString(currentDay, QStringLiteral("yyyy 年 M 月 d 日 · dddd")));

        const bool isEmpty = sessions_.isEmpty();
        emptyCard_->setVisible(isEmpty);
        scrollArea_->setVisible(!isEmpty);

        clearCards();

        int pendingCount = 0;
        int completedCount = 0;
        int skippedCount = 0;
        QString upcoming;
        QString countdownText;
        const QTime now = QTime::currentTime();
        const bool editable = (currentDay >= today);

        for (int i = 0; i < sessions_.size(); ++i) {
            const auto &session = sessions_[i];
            if (session.status == Status::Completed) ++completedCount;
            else if (session.status == Status::Skipped) ++skippedCount;
            else ++pendingCount;

            const bool isNext = upcoming.isEmpty() && session.status == Status::Pending
                && (currentDay > today || (currentDay == today && session.plan.time >= now));
            if (isNext) {
                upcoming = timeRange(session.plan) + QStringLiteral("  ·  ") + session.plan.title;
                if (currentDay == today) countdownText = formatCountdown(session.plan, now);
            }

            auto *card = new SessionCard(session, isNext, editable, agendaList_);
            connect(card, &SessionCard::statusChanged, this, [this](const Session &s, Status st) {
                try {
                    store_.setStatus(s.plan.id, s.date, st);
                } catch (const std::exception &e) {
                    showError(e);
                }
                // Let the combo box finish emitting its signal before rebuilding cards.
                QTimer::singleShot(0, this, &Window::refresh);
            });
            connect(card, &SessionCard::editRequested, this, [this](const Session &s) {
                editSession(s, false);
            });
            connect(card, &SessionCard::deleteRequested, this, [this](const Session &s) {
                editSession(s, true);
            });
            agendaLayout_->addWidget(card);
        }
        agendaLayout_->addStretch();

        // Update Next Session Hero Card
        if (!upcoming.isEmpty()) {
            nextBadge_->setText(QStringLiteral("下一项学习"));
            next_->setText(upcoming);
            if (!countdownText.isEmpty()) {
                countdown_->setText(countdownText);
                countdown_->show();
            } else {
                countdown_->hide();
            }
        } else if (!isEmpty && pendingCount == 0) {
            nextBadge_->setText(QStringLiteral("今日小结"));
            next_->setText(QStringLiteral("所选日期的学习安排已全部处理完成。"));
            countdown_->hide();
        } else {
            nextBadge_->setText(QStringLiteral("下一项学习"));
            next_->setText(QStringLiteral("所选日期没有待开始的学习安排。"));
            countdown_->hide();
        }

        // Update Sidebar Daily Progress Card
        const int total = static_cast<int>(sessions_.size());
        progressSummary_->setText(QStringLiteral("%1 / %2 已完成").arg(completedCount).arg(total));
        progressBar_->setValue(total > 0 ? (completedCount * 100 / total) : 0);
        if (total == 0) {
            progressDetail_->setText(QStringLiteral("这一天暂无学习安排"));
        } else {
            progressDetail_->setText(
                QStringLiteral("待学习 %1  ·  已完成 %2  ·  已跳过 %3")
                    .arg(pendingCount)
                    .arg(completedCount)
                    .arg(skippedCount));
        }
    } catch (const std::exception &e) {
        statusBar()->showMessage(QStringLiteral("读取日程失败：") + QString::fromUtf8(e.what()));
    }
}

void Window::createPlan() {
    Plan plan;
    plan.start = qMax(selectedDate(), QDate::currentDate());
    Editor editor(plan, plan.start, false, false, this);
    if (editor.exec() != QDialog::Accepted) return;
    try {
        store_.create(editor.plan());
        calendar_->refreshMarks();
        calendar_->setSelectedDate(editor.plan().start);
        refresh();
    } catch (const std::exception &e) {
        showError(e);
    }
}

void Window::editSession(const Session &session, bool deleting) {
    if (selectedDate() < QDate::currentDate()) return;
    const auto range = ScopeDialog::choose(deleting, this);
    if (!range.has_value()) return;
    try {
        if (deleting) {
            store_.remove(session, *range);
        } else {
            Editor editor(session.plan, session.date, true, *range == Scope::OnlyThis, this);
            if (editor.exec() != QDialog::Accepted) return;
            store_.edit(session, editor.plan(), *range);
        }
        calendar_->refreshMarks();
        refresh();
    } catch (const std::exception &e) {
        showError(e);
    }
}

void Window::tick() {
    try {
        const auto now = QDateTime::currentDateTimeUtc();
        const auto due = reminder_.poll(now, elapsed_.elapsed(), QTimeZone::systemTimeZone());
        if (!due.isEmpty()) {
            QStringList lines;
            for (const auto &session : due) {
                lines.append(session.plan.title + QStringLiteral("  ") + timeRange(session.plan));
            }
            notificationDate_ = due.first().date;
            tray_->showMessage(QStringLiteral("该学习了 · StudyAgenda"), lines.join('\n'), QSystemTrayIcon::Information);
            refresh();
        }
        const auto today = QDate::currentDate();
        if (today != today_) {
            const bool follow = selectedDate() == today_;
            today_ = today;
            if (follow) calendar_->setSelectedDate(today);
            calendar_->refreshMarks();
            refresh();
        }
    } catch (const std::exception &e) {
        statusBar()->showMessage(QStringLiteral("提醒失败：") + QString::fromUtf8(e.what()));
    }
}

void Window::closeEvent(QCloseEvent *event) {
    if (background_ && tray_->isVisible()) {
        hide();
        event->ignore();
    } else {
        QMainWindow::closeEvent(event);
    }
}

bool Window::nativeEvent(const QByteArray &type, void *message, qintptr *result) {
#ifdef Q_OS_WIN
    const auto *msg = static_cast<MSG *>(message);
    if (msg->message == WM_POWERBROADCAST || msg->message == WM_TIMECHANGE || msg->message == WM_SETTINGCHANGE) {
        reminder_.reset();
    }
#endif
    return QMainWindow::nativeEvent(type, message, result);
}

} // namespace agenda
