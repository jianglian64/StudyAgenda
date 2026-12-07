#include "store.h"
#include <QFileInfo>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <algorithm>

namespace agenda {
namespace {
QSqlQuery run(const QSqlDatabase &db, const QString &sql, const QVariantList &args = {}) {
    QSqlQuery query(db);
    if (!query.prepare(sql)) throw StoreError(query.lastError().text());
    for (const auto &arg : args) query.addBindValue(arg);
    if (!query.exec()) throw StoreError(query.lastError().text());
    return query;
}
QString nonNull(const QString &text) { return text.isNull() ? QStringLiteral("") : text; }
QVariantList fields(const Plan &p) {
    return {p.title.trimmed(), p.time.toString("HH:mm"), p.duration, nonNull(p.notes),
            p.start.toString(Qt::ISODate), p.end.isValid() ? QVariant(p.end.toString(Qt::ISODate)) : QVariant(), p.weekdays};
}
void validate(const Plan &p) {
    const auto error = validationError(p);
    if (!error.isEmpty()) throw StoreError(error);
}
}
Store::Store(const QString &path) : connection_(QUuid::createUuid().toString()) {
    if (path != ":memory:" && !QDir().mkpath(QFileInfo(path).absolutePath()))
        throw StoreError(QStringLiteral("无法创建数据目录：") + path);
    db_ = QSqlDatabase::addDatabase("QSQLITE", connection_);
    db_.setDatabaseName(path);
    if (!db_.open()) {
        const auto error = db_.lastError().text();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(connection_);
        throw StoreError(error);
    }
    try {
        run(db_, "PRAGMA foreign_keys=ON");
        run(db_, "PRAGMA busy_timeout=5000");
        run(db_, "PRAGMA journal_mode=WAL");
        auto version = run(db_, "PRAGMA user_version");
        version.next();
        if (version.value(0).toInt() > 1) throw StoreError(QStringLiteral("数据库来自更新版本的 StudyAgenda。"));
        transaction([&] {
            run(db_, "CREATE TABLE IF NOT EXISTS plans("
                     "id INTEGER PRIMARY KEY, title TEXT NOT NULL, time TEXT NOT NULL, duration INTEGER NOT NULL,"
                     "notes TEXT NOT NULL, start TEXT NOT NULL, end TEXT, weekdays INTEGER NOT NULL)");
            run(db_, "CREATE TABLE IF NOT EXISTS exceptions("
                     "plan_id INTEGER NOT NULL REFERENCES plans(id), date TEXT NOT NULL,"
                     "title TEXT NOT NULL, time TEXT NOT NULL, duration INTEGER NOT NULL, notes TEXT NOT NULL,"
                     "cancelled INTEGER NOT NULL DEFAULT 0, PRIMARY KEY(plan_id,date))");
            run(db_, "CREATE TABLE IF NOT EXISTS progress("
                     "plan_id INTEGER NOT NULL REFERENCES plans(id), date TEXT NOT NULL,"
                     "status INTEGER NOT NULL CHECK(status BETWEEN 0 AND 2), PRIMARY KEY(plan_id,date))");
            run(db_, "CREATE TABLE IF NOT EXISTS reminders("
                     "plan_id INTEGER NOT NULL REFERENCES plans(id), date TEXT NOT NULL, PRIMARY KEY(plan_id,date))");
            run(db_, "PRAGMA user_version=1");
        });
    } catch (...) {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(connection_);
        throw;
    }
}
Store::~Store() {
    db_.close();
    db_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(connection_);
}
void Store::transaction(const std::function<void()> &operation) {
    if (!db_.transaction()) throw StoreError(db_.lastError().text());
    try {
        operation();
        if (!db_.commit()) throw StoreError(db_.lastError().text());
    } catch (...) { db_.rollback(); throw; }
}
qint64 Store::insert(const Plan &plan) {
    validate(plan);
    return run(db_, "INSERT INTO plans(title,time,duration,notes,start,end,weekdays) VALUES(?,?,?,?,?,?,?)", fields(plan))
        .lastInsertId().toLongLong();
}
qint64 Store::create(const Plan &plan) {
    if (plan.start < QDate::currentDate()) throw StoreError(QStringLiteral("新计划应从今天或未来开始。"));
    return insert(plan);
}
QVector<Session> Store::sessions(QDate date) const {
    const auto day = date.toString(Qt::ISODate);
    auto query = run(db_,
        "SELECT p.id,COALESCE(e.title,p.title),COALESCE(e.time,p.time),COALESCE(e.duration,p.duration),"
        "COALESCE(e.notes,p.notes),p.start,p.end,p.weekdays,COALESCE(s.status,0) "
        "FROM plans p LEFT JOIN exceptions e ON e.plan_id=p.id AND e.date=? "
        "LEFT JOIN progress s ON s.plan_id=p.id AND s.date=? "
        "WHERE p.start<=? AND (p.end IS NULL OR p.end>=?) AND COALESCE(e.cancelled,0)=0",
        {day,day,day,day});
    QVector<Session> result;
    while (query.next()) {
        Plan p;
        p.id = query.value(0).toLongLong();
        p.title = query.value(1).toString();
        p.time = QTime::fromString(query.value(2).toString(), "HH:mm");
        p.duration = query.value(3).toInt();
        p.notes = query.value(4).toString();
        p.start = QDate::fromString(query.value(5).toString(), Qt::ISODate);
        p.end = QDate::fromString(query.value(6).toString(), Qt::ISODate);
        p.weekdays = query.value(7).toInt();
        if (occursOn(p, date)) result.append({p, date, static_cast<Status>(query.value(8).toInt())});
    }
    std::sort(result.begin(), result.end(), [](const Session &a, const Session &b) {
        if (a.plan.time != b.plan.time) return a.plan.time < b.plan.time;
        return a.plan.id < b.plan.id;
    });
    return result;
}
void Store::setStatus(qint64 id, QDate date, Status status) {
    run(db_, "INSERT INTO progress(plan_id,date,status) VALUES(?,?,?) "
             "ON CONFLICT(plan_id,date) DO UPDATE SET status=excluded.status",
        {id, date.toString(Qt::ISODate), static_cast<int>(status)});
}
void Store::edit(const Session &session, const Plan &replacement, Scope scope) {
    validate(replacement);
    if (session.date < QDate::currentDate()) throw StoreError(QStringLiteral("历史安排仅支持更新完成状态。"));
    if (scope == Scope::ThisAndFuture && replacement.start != session.date)
        throw StoreError(QStringLiteral("修改未来安排应从所选日期生效。"));
    transaction([&] {
        const auto day = session.date.toString(Qt::ISODate);
        if (scope == Scope::OnlyThis) {
            run(db_, "INSERT INTO exceptions(plan_id,date,title,time,duration,notes,cancelled) VALUES(?,?,?,?,?,?,0) "
                     "ON CONFLICT(plan_id,date) DO UPDATE SET title=excluded.title,time=excluded.time,"
                     "duration=excluded.duration,notes=excluded.notes,cancelled=0",
                {session.plan.id, day, replacement.title.trimmed(), replacement.time.toString("HH:mm"),
                 replacement.duration, nonNull(replacement.notes)});
        } else {
            run(db_, "UPDATE plans SET end=? WHERE id=?", {session.date.addDays(-1).toString(Qt::ISODate),session.plan.id});
            const qint64 nextId = insert(replacement);
            for (const QString &table : {QStringLiteral("progress"), QStringLiteral("reminders")})
                run(db_, "UPDATE " + table + " SET plan_id=? WHERE plan_id=? AND date>=?", {nextId,session.plan.id,day});
            run(db_, "DELETE FROM exceptions WHERE plan_id=? AND date>=?", {session.plan.id,day});
        }
    });
}
void Store::remove(const Session &session, Scope scope) {
    if (session.date < QDate::currentDate()) throw StoreError(QStringLiteral("不能删除历史安排。"));
    if (scope == Scope::OnlyThis) {
        run(db_, "INSERT INTO exceptions(plan_id,date,title,time,duration,notes,cancelled) VALUES(?,?,?,?,?,?,1) "
                 "ON CONFLICT(plan_id,date) DO UPDATE SET cancelled=1",
            {session.plan.id,session.date.toString(Qt::ISODate),session.plan.title,session.plan.time.toString("HH:mm"),
             session.plan.duration,nonNull(session.plan.notes)});
    } else {
        run(db_, "UPDATE plans SET end=? WHERE id=?", {session.date.addDays(-1).toString(Qt::ISODate),session.plan.id});
    }
}
bool Store::claimReminder(qint64 id, QDate date) {
    return run(db_, "INSERT OR IGNORE INTO reminders(plan_id,date) VALUES(?,?)", {id,date.toString(Qt::ISODate)})
        .numRowsAffected() == 1;
}
QString Store::sqliteVersion() const {
    auto q = run(db_, "SELECT sqlite_version()");
    q.next();
    return q.value(0).toString();
}
}
