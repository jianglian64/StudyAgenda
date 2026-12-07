#pragma once
#include "store.h"
#include <QDateTime>
#include <QTimeZone>

namespace agenda {
// Local schedule times stay local. In a DST overlap use the first occurrence;
// in a DST gap skip the nonexistent local time.
QDateTime localStart(const Session &session, const QTimeZone &zone);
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
}
