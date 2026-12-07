#pragma once
#include <QDate>
#include <QString>
#include <QTime>

namespace agenda {
enum class Status { Pending = 0, Completed = 1, Skipped = 2 };
enum class Scope { OnlyThis, ThisAndFuture };
struct Plan {
    qint64 id = 0;
    QString title;
    QTime time{19, 0};
    int duration = 30;
    QString notes;
    QDate start = QDate::currentDate();
    QDate end;
    int weekdays = 127; // Monday = bit 0, Sunday = bit 6; 127 means daily.
};
struct Session {
    Plan plan;
    QDate date;
    Status status = Status::Pending;
};
bool occursOn(const Plan &plan, QDate date);
QString validationError(const Plan &plan);
QString timeRange(const Plan &plan);
}
