#include "reminder.h"

namespace agenda {
QDateTime localStart(const Session &session, const QTimeZone &zone) {
    const QDateTime result(session.date, session.plan.time, zone, QDateTime::TransitionResolution::RelativeToBefore);
    if (result.date() != session.date || result.time() != session.plan.time) return {};
    return result;
}
void Reminder::reset() { last_ = {}; }
QVector<Session> Reminder::poll(const QDateTime &now, qint64 monotonicMs, const QTimeZone &zone) {
    QVector<Session> due;
    const qint64 elapsed = last_.isValid() ? last_.msecsTo(now) : 0;
    const qint64 monotonicElapsed = monotonicMs - lastMonotonic_;
    const bool continuous = last_.isValid() && elapsed > 0 && elapsed <= 5000
        && monotonicElapsed > 0 && monotonicElapsed <= 5000
        && qAbs(elapsed - monotonicElapsed) <= 1500
        && zoneId_ == zone.id() && offset_ == zone.offsetFromUtc(now);
    const auto previous = last_;
    last_ = now;
    lastMonotonic_ = monotonicMs;
    zoneId_ = zone.id();
    offset_ = zone.offsetFromUtc(now);
    if (!continuous) return due;
    const QDate today = now.toTimeZone(zone).date();
    const QDate first = previous.toTimeZone(zone).date();
    for (QDate date = first; date <= today; date = date.addDays(1)) {
        for (const auto &session : store_.sessions(date)) {
            const auto start = localStart(session, zone);
            if (start.isValid() && start > previous && start <= now
                && store_.claimReminder(session.plan.id, session.date)) due.append(session);
        }
    }
    return due;
}
}
