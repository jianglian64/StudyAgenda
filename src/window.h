#pragma once
#include "reminder.h"
#include <QElapsedTimer>
#include <QMainWindow>
#include <QSystemTrayIcon>
#include <memory>
#include <optional>

class QAction;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QCloseEvent;

namespace agenda {

class CountdownWindow;
class PaperCalendar;

class Window : public QMainWindow {
    Q_OBJECT
public:
    explicit Window(Store &store, bool background = true, QWidget *parent = nullptr);
    ~Window() override;
    void openDate(QDate date);
    void refresh();
    QDate selectedDate() const;
    bool trayVisible() const;
    bool syncCountdown(const QDateTime &now, qint64 monotonicMs, const QTimeZone &zone, bool autoPopup = true);
    void resetReminderTracking();
    CountdownWindow *countdownWindow() const;
protected:
    void closeEvent(QCloseEvent *event) override;
    bool nativeEvent(const QByteArray &type, void *message, qintptr *result) override;
private:
    Store &store_;
    Reminder reminder_;
    CountdownTracker tracker_;
    QElapsedTimer elapsed_;
    PaperCalendar *calendar_;
    QLabel *dateLabel_;
    QLabel *nextBadge_;
    QLabel *next_;
    QLabel *countdown_;
    QPushButton *openCountdownBtn_;
    QLabel *progressSummary_;
    QLabel *progressDetail_;
    QProgressBar *progressBar_;
    QFrame *emptyCard_;
    QScrollArea *scrollArea_;
    QWidget *agendaList_;
    QWidget *retiredContainer_;
    QVBoxLayout *agendaLayout_;
    QSystemTrayIcon *tray_;
    QAction *openCountdownAction_;
    std::unique_ptr<CountdownWindow> countdownWindow_;
    QVector<Session> sessions_;
    QVector<ActiveSession> activeSessions_;
    QVector<SessionKey> autoPresentedKeys_;
    std::optional<Session> finishedSession_;
    SessionKey collapsedKey_;
    bool initializedCountdown_ = false;
    QDate today_ = QDate::currentDate();
    QDate notificationDate_;
    bool notificationOpensCountdown_ = false;
    bool background_;
    void createPlan();
    void editSession(const Session &session, bool deleting);
    void applySessionStatus(const Session &session, Status status);
    void reopenCountdown();
    void updateLiveCountdownUi();
    void tick();
    void showError(const std::exception &error);
    void clearCards();
};

} // namespace agenda
