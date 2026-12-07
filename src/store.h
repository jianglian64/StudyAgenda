#pragma once
#include "schedule.h"
#include <QSqlDatabase>
#include <QVector>
#include <stdexcept>
#include <functional>

namespace agenda {
class StoreError : public std::runtime_error {
public:
    explicit StoreError(const QString &message) : std::runtime_error(message.toUtf8().constData()) {}
};
class Store {
public:
    explicit Store(const QString &path);
    ~Store();
    Store(const Store &) = delete;
    Store &operator=(const Store &) = delete;
    qint64 create(const Plan &plan);
    QVector<Session> sessions(QDate date) const;
    void setStatus(qint64 id, QDate date, Status status);
    void edit(const Session &session, const Plan &replacement, Scope scope);
    void remove(const Session &session, Scope scope);
    bool claimReminder(qint64 id, QDate date);
    QString sqliteVersion() const;
private:
    QSqlDatabase db_;
    QString connection_;
    qint64 insert(const Plan &plan);
    void transaction(const std::function<void()> &operation);
};
}
