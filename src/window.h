#pragma once
#include "reminder.h"
#include <QElapsedTimer>
#include <QMainWindow>
#include <QSystemTrayIcon>

class QFrame;
class QLabel;
class QProgressBar;
class QScrollArea;
class QVBoxLayout;
class QCloseEvent;

namespace agenda {

class PaperCalendar;

class Window : public QMainWindow {
    Q_OBJECT
public:
    explicit Window(Store &store, bool background = true, QWidget *parent = nullptr);
    void openDate(QDate date);
    void refresh();
    QDate selectedDate() const;
    bool trayVisible() const;
protected:
    void closeEvent(QCloseEvent *event) override;
    bool nativeEvent(const QByteArray &type, void *message, qintptr *result) override;
private:
    Store &store_;
    Reminder reminder_;
    QElapsedTimer elapsed_;
    PaperCalendar *calendar_;
    QLabel *dateLabel_;
    QLabel *nextBadge_;
    QLabel *next_;
    QLabel *countdown_;
    QLabel *progressSummary_;
    QLabel *progressDetail_;
    QProgressBar *progressBar_;
    QFrame *emptyCard_;
    QScrollArea *scrollArea_;
    QWidget *agendaList_;
    QVBoxLayout *agendaLayout_;
    QSystemTrayIcon *tray_;
    QVector<Session> sessions_;
    QDate today_ = QDate::currentDate();
    QDate notificationDate_;
    bool background_;
    void createPlan();
    void editSession(const Session &session, bool deleting);
    void tick();
    void showError(const std::exception &error);
    void clearCards();
};

} // namespace agenda
