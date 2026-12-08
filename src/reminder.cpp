#include "reminder.h"
#include <algorithm>

namespace agenda {
QDateTime localStart(const Session &session, const QTimeZone &zone) {
    const QDateTime result(session.date, session.plan.time, zone, QDateTime::TransitionResolution::RelativeToBefore);
    if (result.date() != session.date || result.time() != session.plan.time) return {};
    return result;
}

QDateTime localEnd(const Session &session, const QTimeZone &zone) {
    const auto start = localStart(session, zone);
    if (!start.isValid() || session.plan.duration <= 0) return {};
    return start.addSecs(static_cast<qint64>(session.plan.duration) * 60);
}

QVector<ActiveSession> activeSessions(Store &store, const QDateTime &now, const QTimeZone &zone) {
    QVector<ActiveSession> result;
    if (!now.isValid()) return result;
    const QDate today = now.toTimeZone(zone).date();
    for (QDate date = today.addDays(-1); date <= today; date = date.addDays(1)) {
        for (const auto &session : store.sessions(date)) {
            if (session.status != Status::Pending) continue;
            const auto start = localStart(session, zone);
            const auto end = localEnd(session, zone);
            if (!start.isValid() || !end.isValid()) continue;
            if (start <= now && now < end) {
                const qint64 totalSecs = static_cast<qint64>(session.plan.duration) * 60;
                const qint64 remMs = now.msecsTo(end);
                const qint64 remSecs = qBound<qint64>(1, (remMs + 999) / 1000, totalSecs);
                result.append(ActiveSession{session, start.toUTC(), end.toUTC(), remSecs, totalSecs});
            }
        }
    }
    std::sort(result.begin(), result.end(), [](const ActiveSession &a, const ActiveSession &b) {
        if (a.startUtc != b.startUtc) return a.startUtc < b.startUtc;
        return a.session.plan.id < b.session.plan.id;
    });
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

void CountdownTracker::reset() {
    last_ = {};
    tracked_.clear();
}

CountdownUpdate CountdownTracker::sync(const QDateTime &now, qint64 monotonicMs, const QTimeZone &zone) {
    CountdownUpdate update;
    const qint64 elapsed = last_.isValid() ? last_.msecsTo(now) : 0;
    const qint64 monotonicElapsed = monotonicMs - lastMonotonic_;
    const bool continuous = last_.isValid() && elapsed >= 0 && elapsed <= 5000
        && monotonicElapsed >= 0 && monotonicElapsed <= 5000
        && qAbs(elapsed - monotonicElapsed) <= 1500
        && zoneId_ == zone.id() && offset_ == zone.offsetFromUtc(now);

    update.active = activeSessions(store_, now, zone);

    auto containsKey = [](const auto &list, const SessionKey &key) {
        return std::any_of(list.begin(), list.end(), [&](const auto &item) { return item.key() == key; });
    };

    for (const auto &item : update.active) {
        if (!containsKey(tracked_, item.key())) {
            update.started.append(item);
        }
    }

    if (continuous) {
        for (const auto &prev : tracked_) {
            if (containsKey(update.active, prev.key())) continue;
            if (now < prev.endUtc) continue;
            for (const auto &current : store_.sessions(prev.session.date)) {
                if (current.plan.id != prev.session.plan.id) continue;
                if (current.status != Status::Pending) break;
                const auto currentEnd = localEnd(current, zone);
                if (currentEnd.isValid() && currentEnd <= now) {
                    update.finished.append(current);
                }
                break;
            }
        }
    }

    tracked_.clear();
    tracked_.reserve(update.active.size());
    for (const auto &item : update.active) {
        tracked_.append(TrackedEntry{item.session, item.endUtc});
    }
    last_ = now;
    lastMonotonic_ = monotonicMs;
    zoneId_ = zone.id();
    offset_ = zone.offsetFromUtc(now);
    return update;
}
}
