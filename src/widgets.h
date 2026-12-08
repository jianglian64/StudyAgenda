#pragma once
#include "schedule.h"
#include "store.h"
#include <QCalendarWidget>
#include <QDialog>
#include <QFrame>
#include <QSet>
#include <optional>

namespace agenda {

class FrostedDialog : public QDialog {
    Q_OBJECT
public:
    explicit FrostedDialog(QWidget *parent = nullptr);
    bool isFrostedActive() const { return frostedActive_; }
    void prepareBackdrop();
protected:
    void showEvent(QShowEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
private:
    bool frostedActive_ = false;
    bool backdropApplied_ = false;
    void applyNativeBackdrop();
};

class PaperCalendar : public QCalendarWidget {
    Q_OBJECT
public:
    explicit PaperCalendar(Store &store, QWidget *parent = nullptr);
    void refreshMarks();
protected:
    void paintCell(QPainter *painter, const QRect &rect, QDate date) const override;
private:
    Store &store_;
    QSet<QDate> markedDates_;
};

class SessionCard : public QFrame {
    Q_OBJECT
public:
    SessionCard(const Session &session, bool isNext, bool isActive, bool editable, QWidget *parent = nullptr);
    const Session &session() const { return session_; }
signals:
    void statusChanged(const Session &session, Status status);
    void editRequested(const Session &session);
    void deleteRequested(const Session &session);
protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
private:
    Session session_;
    bool editable_;
};

class ScopeDialog : public FrostedDialog {
    Q_OBJECT
public:
    static std::optional<Scope> choose(bool deleting, QWidget *parent = nullptr);
private:
    explicit ScopeDialog(bool deleting, QWidget *parent = nullptr);
    std::optional<Scope> choice_;
};

class NoticeDialog : public FrostedDialog {
    Q_OBJECT
public:
    static void showError(const QString &title, const QString &message, QWidget *parent = nullptr);
private:
    NoticeDialog(const QString &title, const QString &message, QWidget *parent = nullptr);
};

QString repeatSummary(const Plan &plan);

} // namespace agenda
