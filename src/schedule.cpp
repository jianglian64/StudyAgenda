#include "schedule.h"

namespace agenda {
bool occursOn(const Plan &plan, QDate date) {
    return date.isValid() && date >= plan.start && (!plan.end.isValid() || date <= plan.end)
        && (plan.weekdays & (1 << (date.dayOfWeek() - 1)));
}
QString validationError(const Plan &plan) {
    if (plan.title.trimmed().isEmpty()) return QStringLiteral("请输入学习标题。");
    if (plan.title.size() > 120) return QStringLiteral("标题不能超过 120 个字符。");
    if (!plan.time.isValid()) return QStringLiteral("请选择有效的开始时间。");
    if (plan.duration < 1 || plan.duration > 1440) return QStringLiteral("持续时长应为 1–1440 分钟。");
    if (!plan.start.isValid()) return QStringLiteral("请选择有效的生效日期。");
    if (plan.end.isValid() && plan.end < plan.start) return QStringLiteral("结束日期不能早于生效日期。");
    if (plan.weekdays < 1 || plan.weekdays > 127) return QStringLiteral("请至少选择一个重复星期。");
    return {};
}
QString timeRange(const Plan &plan) {
    const int total = plan.time.hour() * 60 + plan.time.minute() + plan.duration;
    return plan.time.toString("HH:mm") + QStringLiteral("–")
        + plan.time.addSecs(plan.duration * 60).toString("HH:mm")
        + (total >= 1440 ? QStringLiteral("（次日）") : QString());
}
}
