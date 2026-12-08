#include "countdown.h"
#include "theme.h"
#include <QCloseEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QShowEvent>
#include <QStyle>
#include <QVBoxLayout>
#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#endif

namespace agenda {

QString formatRemainingClock(qint64 seconds) {
    const qint64 clamped = qMax<qint64>(0, seconds);
    const qint64 hours = clamped / 3600;
    const qint64 mins = (clamped % 3600) / 60;
    const qint64 secs = clamped % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(mins, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

CountdownWindow::CountdownWindow(QWidget *parent) : FrostedDialog(parent) {
    setObjectName("countdownWindow");
    setWindowTitle(QStringLiteral("StudyAgenda · 学习倒计时"));
    setWindowIcon(theme::appIcon());
    setModal(false);
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
    setMinimumWidth(372);
    setMaximumWidth(440);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // Header: Status pill + Always-on-top + Collapse
    auto *header = new QHBoxLayout;
    header->setSpacing(8);

    statusBadge_ = new QLabel(QStringLiteral("正在学习"));
    statusBadge_->setObjectName("countdownStatusBadge");
    statusBadge_->setStyleSheet(
        "font-size:12px;font-weight:600;color:#A05A29;background:#F5E2D0;"
        "border:1px solid #E8C9AE;border-radius:10px;padding:3px 10px;");
    header->addWidget(statusBadge_);
    header->addStretch();

    pinBtn_ = new QPushButton(QStringLiteral("置顶"));
    pinBtn_->setObjectName("countdownPin");
    pinBtn_->setProperty("chip", true);
    pinBtn_->setCheckable(true);
    pinBtn_->setChecked(alwaysOnTop_);
    pinBtn_->setCursor(Qt::PointingHandCursor);
    pinBtn_->setFocusPolicy(Qt::NoFocus);
    pinBtn_->setAutoDefault(false);
    connect(pinBtn_, &QPushButton::toggled, this, &CountdownWindow::setAlwaysOnTop);
    header->addWidget(pinBtn_);

    collapseBtn_ = new QPushButton(QStringLiteral("收起"));
    collapseBtn_->setObjectName("countdownCollapse");
    collapseBtn_->setProperty("ghost", true);
    collapseBtn_->setCursor(Qt::PointingHandCursor);
    collapseBtn_->setFocusPolicy(Qt::NoFocus);
    collapseBtn_->setAutoDefault(false);
    connect(collapseBtn_, &QPushButton::clicked, this, [this] {
        hide();
        emit collapsed();
    });
    header->addWidget(collapseBtn_);
    root->addLayout(header);

    // Main frosted card
    auto *card = new QFrame;
    card->setProperty("glassCard", true);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(8);

    titleLabel_ = new QLabel;
    titleLabel_->setObjectName("countdownTitle");
    titleLabel_->setWordWrap(true);
    titleLabel_->setStyleSheet("font-size:16px;font-weight:600;color:#2E2A25;background:transparent;");
    cardLayout->addWidget(titleLabel_);

    rangeLabel_ = new QLabel;
    rangeLabel_->setObjectName("countdownRange");
    rangeLabel_->setStyleSheet("font-size:12px;color:#6B645B;background:transparent;");
    cardLayout->addWidget(rangeLabel_);

    notesLabel_ = new QLabel;
    notesLabel_->setWordWrap(true);
    notesLabel_->setStyleSheet("font-size:12px;color:#7A7269;background:transparent;");
    notesLabel_->hide();
    cardLayout->addWidget(notesLabel_);

    clockLabel_ = new QLabel(QStringLiteral("00:00"));
    clockLabel_->setObjectName("countdownClock");
    clockLabel_->setAlignment(Qt::AlignCenter);
    clockLabel_->setStyleSheet(
        "font-family:'Segoe UI', 'Microsoft YaHei UI', sans-serif;"
        "font-size:40px;font-weight:700;color:#B86B35;background:transparent;padding:4px 0px;");
    cardLayout->addWidget(clockLabel_);

    progressBar_ = new QProgressBar;
    progressBar_->setObjectName("countdownProgress");
    progressBar_->setProperty("finished", false);
    progressBar_->setTextVisible(false);
    progressBar_->setRange(0, 1000);
    progressBar_->setValue(0);
    progressBar_->setFixedHeight(8);
    cardLayout->addWidget(progressBar_);

    hintLabel_ = new QLabel;
    hintLabel_->setAlignment(Qt::AlignCenter);
    hintLabel_->setWordWrap(true);
    hintLabel_->setStyleSheet("font-size:12px;color:#6B645B;background:transparent;");
    hintLabel_->hide();
    cardLayout->addWidget(hintLabel_);

    // Optional overlap switcher row
    overlapRow_ = new QWidget;
    overlapRow_->setStyleSheet("background:transparent;");
    auto *overlapLayout = new QHBoxLayout(overlapRow_);
    overlapLayout->setContentsMargins(0, 2, 0, 0);
    overlapLayout->setSpacing(8);
    overlapLabel_ = new QLabel;
    overlapLabel_->setStyleSheet("font-size:12px;color:#8C6A4A;background:transparent;");
    switchBtn_ = new QPushButton(QStringLiteral("切换任务"));
    switchBtn_->setObjectName("countdownSwitch");
    switchBtn_->setProperty("ghost", true);
    switchBtn_->setCursor(Qt::PointingHandCursor);
    switchBtn_->setFocusPolicy(Qt::NoFocus);
    switchBtn_->setAutoDefault(false);
    connect(switchBtn_, &QPushButton::clicked, this, [this] {
        if (activeSessions_.size() <= 1) return;
        int idx = 0;
        for (int i = 0; i < activeSessions_.size(); ++i) {
            if (activeSessions_[i].key() == selectedKey_) {
                idx = (i + 1) % activeSessions_.size();
                break;
            }
        }
        selectedKey_ = activeSessions_[idx].key();
        renderActive();
    });
    overlapLayout->addWidget(overlapLabel_);
    overlapLayout->addStretch();
    overlapLayout->addWidget(switchBtn_);
    overlapRow_->hide();
    cardLayout->addWidget(overlapRow_);

    root->addWidget(card);

    // Footer action row
    auto *footer = new QHBoxLayout;
    footer->setSpacing(8);

    openAgendaBtn_ = new QPushButton(QStringLiteral("打开日程"));
    openAgendaBtn_->setObjectName("countdownOpenAgenda");
    openAgendaBtn_->setProperty("ghost", true);
    openAgendaBtn_->setCursor(Qt::PointingHandCursor);
    openAgendaBtn_->setFocusPolicy(Qt::NoFocus);
    openAgendaBtn_->setAutoDefault(false);
    connect(openAgendaBtn_, &QPushButton::clicked, this, [this] {
        const auto s = currentSession();
        emit openAgendaRequested(s.date.isValid() ? s.date : QDate::currentDate());
    });
    footer->addWidget(openAgendaBtn_);
    footer->addStretch();

    skipBtn_ = new QPushButton(QStringLiteral("已跳过"));
    skipBtn_->setObjectName("countdownSkip");
    skipBtn_->setCursor(Qt::PointingHandCursor);
    skipBtn_->setFocusPolicy(Qt::NoFocus);
    skipBtn_->setAutoDefault(false);
    connect(skipBtn_, &QPushButton::clicked, this, [this] {
        const auto s = currentSession();
        if (s.plan.id > 0) emit statusChosen(s, Status::Skipped);
    });
    footer->addWidget(skipBtn_);

    completeBtn_ = new QPushButton(QStringLiteral("标记已完成"));
    completeBtn_->setObjectName("countdownComplete");
    completeBtn_->setProperty("completedPrimary", true);
    completeBtn_->setCursor(Qt::PointingHandCursor);
    completeBtn_->setFocusPolicy(Qt::NoFocus);
    completeBtn_->setAutoDefault(false);
    connect(completeBtn_, &QPushButton::clicked, this, [this] {
        const auto s = currentSession();
        if (s.plan.id > 0) emit statusChosen(s, Status::Completed);
    });
    footer->addWidget(completeBtn_);
    root->addLayout(footer);
}

void CountdownWindow::updateRunning(const QVector<ActiveSession> &sessions) {
    finishedMode_ = false;
    activeSessions_ = sessions;
    if (activeSessions_.isEmpty()) {
        selectedKey_ = {};
        hide();
        return;
    }
    bool found = false;
    for (const auto &item : activeSessions_) {
        if (item.key() == selectedKey_) {
            found = true;
            break;
        }
    }
    if (!found) {
        selectedKey_ = activeSessions_.first().key();
    }
    renderActive();
}

void CountdownWindow::renderActive() {
    if (activeSessions_.isEmpty()) return;
    int idx = 0;
    for (int i = 0; i < activeSessions_.size(); ++i) {
        if (activeSessions_[i].key() == selectedKey_) {
            idx = i;
            break;
        }
    }
    const auto &active = activeSessions_[idx];
    const auto &plan = active.session.plan;
    const bool needLayout = !renderedValid_ || renderedFinished_
        || renderedKey_ != active.key()
        || renderedTitle_ != plan.title
        || renderedNotes_ != plan.notes
        || renderedTime_ != plan.time
        || renderedDuration_ != plan.duration
        || renderedOverlapCount_ != activeSessions_.size();

    if (needLayout) {
        statusBadge_->setText(QStringLiteral("正在学习"));
        statusBadge_->setStyleSheet(
            "font-size:12px;font-weight:600;color:#A05A29;background:#F5E2D0;"
            "border:1px solid #E8C9AE;border-radius:10px;padding:3px 10px;");
        collapseBtn_->setText(QStringLiteral("收起"));
        titleLabel_->setText(plan.title);
        rangeLabel_->setText(QStringLiteral("%1  ·  共 %2 分钟").arg(timeRange(plan)).arg(plan.duration));
        if (!plan.notes.isEmpty()) {
            notesLabel_->setText(plan.notes);
            notesLabel_->show();
        } else {
            notesLabel_->hide();
        }
        clockLabel_->setStyleSheet(
            "font-family:'Segoe UI', 'Microsoft YaHei UI', sans-serif;"
            "font-size:40px;font-weight:700;color:#B86B35;background:transparent;padding:4px 0px;");
        if (progressBar_->property("finished").toBool()) {
            progressBar_->setProperty("finished", false);
            progressBar_->style()->unpolish(progressBar_);
            progressBar_->style()->polish(progressBar_);
        }
        hintLabel_->hide();
        if (activeSessions_.size() > 1) {
            overlapLabel_->setText(QStringLiteral("当前同时进行 %1 / %2 项学习").arg(idx + 1).arg(activeSessions_.size()));
            overlapRow_->show();
        } else {
            overlapRow_->hide();
        }

        renderedValid_ = true;
        renderedFinished_ = false;
        renderedKey_ = active.key();
        renderedTitle_ = plan.title;
        renderedNotes_ = plan.notes;
        renderedTime_ = plan.time;
        renderedDuration_ = plan.duration;
        renderedOverlapCount_ = activeSessions_.size();
    } else if (activeSessions_.size() > 1) {
        overlapLabel_->setText(QStringLiteral("当前同时进行 %1 / %2 项学习").arg(idx + 1).arg(activeSessions_.size()));
    }

    clockLabel_->setText(formatRemainingClock(active.remainingSecs));

    const qint64 elapsedSecs = qMax<qint64>(0, active.totalSecs - active.remainingSecs);
    const int permille = active.totalSecs > 0
        ? static_cast<int>(qBound(qint64{0}, elapsedSecs * 1000 / active.totalSecs, qint64{1000}))
        : 0;
    progressBar_->setValue(permille);

    if (needLayout && !isMinimized()) {
        adjustSize();
    }
}

void CountdownWindow::showFinished(const Session &session) {
    finishedMode_ = true;
    finishedSession_ = session;
    activeSessions_.clear();
    selectedKey_ = {session.plan.id, session.date};

    statusBadge_->setText(QStringLiteral("学习时间到"));
    statusBadge_->setStyleSheet(
        "font-size:12px;font-weight:600;color:#3D6B52;background:#EBF3EE;"
        "border:1px solid #C8DFD0;border-radius:10px;padding:3px 10px;");
    collapseBtn_->setText(QStringLiteral("稍后处理"));
    titleLabel_->setText(session.plan.title);
    rangeLabel_->setText(QStringLiteral("%1  ·  共 %2 分钟").arg(timeRange(session.plan)).arg(session.plan.duration));
    if (!session.plan.notes.isEmpty()) {
        notesLabel_->setText(session.plan.notes);
        notesLabel_->show();
    } else {
        notesLabel_->hide();
    }

    clockLabel_->setText(QStringLiteral("00:00"));
    clockLabel_->setStyleSheet(
        "font-family:'Segoe UI', 'Microsoft YaHei UI', sans-serif;"
        "font-size:40px;font-weight:700;color:#3D6B52;background:transparent;padding:4px 0px;");

    if (!progressBar_->property("finished").toBool()) {
        progressBar_->setProperty("finished", true);
        progressBar_->style()->unpolish(progressBar_);
        progressBar_->style()->polish(progressBar_);
    }
    progressBar_->setValue(1000);

    hintLabel_->setText(QStringLiteral("本段学习时间已结束，请记录本次学习状态。"));
    hintLabel_->show();
    overlapRow_->hide();

    renderedValid_ = true;
    renderedFinished_ = true;
    renderedKey_ = {session.plan.id, session.date};
    renderedTitle_ = session.plan.title;
    renderedNotes_ = session.plan.notes;
    renderedTime_ = session.plan.time;
    renderedDuration_ = session.plan.duration;
    renderedOverlapCount_ = 0;

    if (!isMinimized()) {
        adjustSize();
    }
}

void CountdownWindow::clearAndHide() {
    finishedMode_ = false;
    renderedValid_ = false;
    activeSessions_.clear();
    selectedKey_ = {};
    finishedSession_ = {};
    hide();
}

Session CountdownWindow::currentSession() const {
    if (finishedMode_) return finishedSession_;
    for (const auto &item : activeSessions_) {
        if (item.key() == selectedKey_) return item.session;
    }
    return activeSessions_.isEmpty() ? Session{} : activeSessions_.first().session;
}

SessionKey CountdownWindow::currentKey() const {
    const auto s = currentSession();
    return {s.plan.id, s.date};
}

void CountdownWindow::setAlwaysOnTop(bool on) {
    if (alwaysOnTop_ == on && pinBtn_->isChecked() == on) return;
    alwaysOnTop_ = on;
    if (pinBtn_->isChecked() != on) {
        const QSignalBlocker blocker(pinBtn_);
        pinBtn_->setChecked(on);
    }
    applyTopMost();
}

void CountdownWindow::applyTopMost() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName().compare(QStringLiteral("windows"), Qt::CaseInsensitive) == 0) {
        if (isVisible()) {
            const auto hwnd = reinterpret_cast<HWND>(winId());
            if (hwnd) {
                SetWindowPos(hwnd, alwaysOnTop_ ? HWND_TOPMOST : HWND_NOTOPMOST,
                    0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
        }
        return;
    }
#endif
    const bool currentlyOnTop = windowFlags().testFlag(Qt::WindowStaysOnTopHint);
    if (currentlyOnTop == alwaysOnTop_) return;
    const bool wasVisible = isVisible();
    setWindowFlag(Qt::WindowStaysOnTopHint, alwaysOnTop_);
    if (wasVisible) show();
}

void CountdownWindow::positionInitial() {
    if (positioned_) return;
    positioned_ = true;
    const auto *screen = QGuiApplication::primaryScreen();
    if (!screen) return;
    const QRect avail = screen->availableGeometry();
    adjustSize();
    const int x = avail.right() - width() - 24;
    const int y = avail.bottom() - height() - 24;
    move(qMax(avail.left() + 16, x), qMax(avail.top() + 16, y));
}

void CountdownWindow::present(bool activate) {
    prepareBackdrop();
    if (!positioned_) positionInitial();
    if (isMinimized()) showNormal();
    else show();
    applyTopMost();
    raise();
    if (activate) activateWindow();
}

void CountdownWindow::showEvent(QShowEvent *event) {
    FrostedDialog::showEvent(event);
    applyTopMost();
}

void CountdownWindow::closeEvent(QCloseEvent *event) {
    hide();
    event->ignore();
    emit collapsed();
}

} // namespace agenda
