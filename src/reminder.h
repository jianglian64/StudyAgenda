#pragma once
#include "store.h"
#include <QDateTime>
#include <QTimeZone>

namespace agenda {
// Local schedule times stay local. In a DST overlap use the first occurrence;
// in a DST gap skip the nonexistent local time.
QDateTime localStart(const Session &session, const QTimeZone &zone);
QDateTime localEnd(const Session &session, const QTimeZone &zone);

struct SessionKey {
    qint64 planId = 0;
    QDate date;
    bool isValid() const { return planId > 0 && date.isValid(); }
    bool operator==(const SessionKey &other) const { return planId == other.planId && date == other.date; }
    bool operator!=(const SessionKey &other) const { return !(*this == other); }
};

struct ActiveSession {
    Session session;
    QDateTime startUtc;
    QDateTime endUtc;
    qint64 remainingSecs = 0;
    qint64 totalSecs = 0;
    SessionKey key() const { return {session.plan.id, session.date}; }
};

struct CountdownUpdate {
    QVector<ActiveSession> active;
    QVector<ActiveSession> started;
    QVector<Session> finished;
};

QVector<ActiveSession> activeSessions(Store &store, const QDateTime &now, const QTimeZone &zone);

class Reminder {
public:
    explicit Reminder(Store &store) : store_(store) {}
    void reset();
    QVector<Session> poll(const QDateTime &now, qint64 monotonicMs, const QTimeZone &zone);
private:
    Store &store_;
    QDateTime last_;
    qint64 lastMonotonic_ = 0;
    QByteArray zoneId_;
    int offset_ = 0;
};

class CountdownTracker {
public:
    explicit CountdownTracker(Store &store) : store_(store) {}
    void reset();
    CountdownUpdate sync(const QDateTime &now, qint64 monotonicMs, const QTimeZone &zone);
private:
    struct TrackedEntry {
        Session session;
        QDateTime endUtc;
        SessionKey key() const { return {session.plan.id, session.date}; }
    };
    Store &store_;
    QVector<TrackedEntry> tracked_;
    QDateTime last_;
    qint64 lastMonotonic_ = 0;
    QByteArray zoneId_;
    int offset_ = 0;
};
}
