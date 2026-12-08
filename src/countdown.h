#pragma once
#include "reminder.h"
#include "widgets.h"

class QCloseEvent;
class QLabel;
class QProgressBar;
class QPushButton;
class QShowEvent;
class QWidget;

namespace agenda {

QString formatRemainingClock(qint64 seconds);

class CountdownWindow : public FrostedDialog {
    Q_OBJECT
public:
    explicit CountdownWindow(QWidget *parent = nullptr);

    void updateRunning(const QVector<ActiveSession> &sessions);
    void showFinished(const Session &session);
    void clearAndHide();

    void setAlwaysOnTop(bool on);
    bool isAlwaysOnTop() const { return alwaysOnTop_; }
    bool isFinishedMode() const { return finishedMode_; }
    Session currentSession() const;
    SessionKey currentKey() const;

    void present(bool activate = false);

signals:
    void statusChosen(const Session &session, Status status);
    void openAgendaRequested(QDate date);
    void collapsed();

protected:
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    QLabel *statusBadge_;
    QPushButton *pinBtn_;
    QPushButton *collapseBtn_;
    QLabel *titleLabel_;
    QLabel *rangeLabel_;
    QLabel *notesLabel_;
    QLabel *clockLabel_;
    QLabel *hintLabel_;
    QProgressBar *progressBar_;
    QWidget *overlapRow_;
    QLabel *overlapLabel_;
    QPushButton *switchBtn_;
    QPushButton *completeBtn_;
    QPushButton *skipBtn_;
    QPushButton *openAgendaBtn_;

    QVector<ActiveSession> activeSessions_;
    SessionKey selectedKey_;
    Session finishedSession_;
    bool finishedMode_ = false;
    bool alwaysOnTop_ = true;
    bool positioned_ = false;
    bool renderedValid_ = false;
    bool renderedFinished_ = false;
    SessionKey renderedKey_;
    QString renderedTitle_;
    QString renderedNotes_;
    QTime renderedTime_;
    int renderedDuration_ = 0;
    qsizetype renderedOverlapCount_ = 0;

    void renderActive();
    void applyTopMost();
    void positionInitial();
};

} // namespace agenda
