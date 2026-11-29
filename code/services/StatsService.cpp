#include "StatsService.h"
#include "../core/DatabaseManager.h"
#include "MenuService.h"

#include <QDate>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
int storeIdForMerchant(int merchantId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT id FROM stores WHERE merchant_id = ?"));
    query.addBindValue(merchantId);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}
}

MerchantStats StatsService::merchantDaily(int merchantId, QString *error)
{
    MerchantStats stats;
    const int storeId = storeIdForMerchant(merchantId);
    if (storeId == 0) {
        if (error) {
            *error = QStringLiteral("店铺不存在");
        }
        return stats;
    }
    QSqlQuery countQuery(DatabaseManager::instance().db());
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM orders WHERE store_id = ? AND date(created_at) = date('now','localtime')"));
    countQuery.addBindValue(storeId);
    if (countQuery.exec() && countQuery.next()) {
        stats.orderCount = countQuery.value(0).toInt();
    }
    QSqlQuery revenueQuery(DatabaseManager::instance().db());
    revenueQuery.prepare(QStringLiteral(
        "SELECT COALESCE(SUM(total_amount), 0) FROM orders "
        "WHERE store_id = ? AND status = 'COMPLETED' AND date(created_at) = date('now','localtime')"));
    revenueQuery.addBindValue(storeId);
    if (revenueQuery.exec() && revenueQuery.next()) {
        stats.revenue = revenueQuery.value(0).toDouble();
    }
    MenuService menuService;
    for (const Dish &dish : menuService.topDishes(storeId, 5)) {
        stats.topDishes.append(qMakePair(dish.name, dish.salesCount));
    }
    return stats;
}

PlatformStats StatsService::platformDaily(QString *error)
{
    Q_UNUSED(error);
    PlatformStats stats;
    QSqlQuery orderQuery(DatabaseManager::instance().db());
    if (orderQuery.exec(QStringLiteral(
            "SELECT COUNT(*) FROM orders WHERE date(created_at) = date('now','localtime')"))
        && orderQuery.next()) {
        stats.orderCount = orderQuery.value(0).toInt();
    }
    QSqlQuery refundQuery(DatabaseManager::instance().db());
    if (refundQuery.exec(QStringLiteral(
            "SELECT COUNT(*) FROM refund_records WHERE date(created_at) = date('now','localtime')"))
        && refundQuery.next()) {
        stats.refundCount = refundQuery.value(0).toInt();
    }
    QSqlQuery merchantQuery(DatabaseManager::instance().db());
    if (merchantQuery.exec(QStringLiteral(
            "SELECT COUNT(DISTINCT store_id) FROM orders WHERE date(created_at) = date('now','localtime')"))
        && merchantQuery.next()) {
        stats.activeMerchants = merchantQuery.value(0).toInt();
    }
    return stats;
}

int StatsService::riderCompleted(int riderId, QString *error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM delivery_tasks WHERE rider_id = ? AND status = 'DELIVERED' "
        "AND date(delivered_at) = date('now','localtime')"));
    query.addBindValue(riderId);
    if (!query.exec() || !query.next()) {
        if (error) {
            *error = query.lastError().text();
        }
        return 0;
    }
    return query.value(0).toInt();
}

QList<QPair<QString, int>> StatsService::sevenDayOrders(QString *error)
{
    QList<QPair<QString, int>> result;
    QHash<QString, int> counts;
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral(
            "SELECT date(created_at) AS d, COUNT(*) FROM orders "
            "WHERE date(created_at) >= date('now','localtime','-6 days') GROUP BY d"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        counts.insert(query.value(0).toString(), query.value(1).toInt());
    }
    const QDate today = QDate::currentDate();
    for (int i = 6; i >= 0; --i) {
        const QDate date = today.addDays(-i);
        const QString key = date.toString(QStringLiteral("yyyy-MM-dd"));
        result.append(qMakePair(date.toString(QStringLiteral("MM-dd")), counts.value(key, 0)));
    }
    return result;
}
