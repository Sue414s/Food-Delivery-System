#include "StoreService.h"
#include "../core/DatabaseManager.h"
#include "LogService.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Store readStore(const QSqlQuery &query)
{
    Store store;
    store.id = query.value(QStringLiteral("id")).toInt();
    store.merchantId = query.value(QStringLiteral("merchant_id")).toInt();
    store.name = query.value(QStringLiteral("name")).toString();
    store.address = query.value(QStringLiteral("address")).toString();
    store.phone = query.value(QStringLiteral("phone")).toString();
    store.announcement = query.value(QStringLiteral("announcement")).toString();
    store.deliveryFee = query.value(QStringLiteral("delivery_fee")).toDouble();
    store.status = storeStatusFromString(query.value(QStringLiteral("status")).toString());
    store.businessHours = query.value(QStringLiteral("business_hours")).toString();
    return store;
}
}

bool StoreService::isAdmin(int userId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT role, status FROM users WHERE id = ?"));
    query.addBindValue(userId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    return query.value(1).toString() == QStringLiteral("ACTIVE")
        && query.value(0).toString() == QStringLiteral("ADMIN");
}

bool StoreService::merchantStore(int merchantId, Store &store, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT * FROM stores WHERE merchant_id = ?"));
    query.addBindValue(merchantId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        error = QStringLiteral("尚未找到店铺，请先提交入驻申请");
        return false;
    }
    store = readStore(query);
    return true;
}

bool StoreService::storeById(int storeId, Store &store, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT * FROM stores WHERE id = ?"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        error = QStringLiteral("店铺不存在");
        return false;
    }
    store = readStore(query);
    return true;
}

bool StoreService::updateStore(int merchantId, const Store &store, QString &error)
{
    if (store.name.trimmed().isEmpty() || store.address.trimmed().isEmpty()) {
        error = QStringLiteral("店铺名称和地址不能为空");
        return false;
    }
    if (store.deliveryFee < 0) {
        error = QStringLiteral("配送费不能为负数");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE stores SET name = ?, address = ?, phone = ?, announcement = ?, "
        "delivery_fee = ?, business_hours = ? WHERE merchant_id = ?"));
    query.addBindValue(store.name.trimmed());
    query.addBindValue(store.address.trimmed());
    query.addBindValue(store.phone.trimmed());
    query.addBindValue(store.announcement);
    query.addBindValue(store.deliveryFee);
    query.addBindValue(store.businessHours);
    query.addBindValue(merchantId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("修改店铺信息"), QStringLiteral("STORE"),
                    store.id, QString(), store.name, QStringLiteral("商家更新店铺资料"));
    return true;
}

bool StoreService::setStatus(int merchantId, StoreStatus status, QString &error)
{
    if (status != StoreStatus::Open && status != StoreStatus::Resting) {
        error = QStringLiteral("商家只能切换营业中或休息中");
        return false;
    }
    Store store;
    if (!merchantStore(merchantId, store, error)) {
        return false;
    }
    if (store.status != StoreStatus::Open && store.status != StoreStatus::Resting) {
        error = QStringLiteral("店铺尚未通过审核或已被封禁，不能切换营业状态");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE stores SET status = ? WHERE merchant_id = ?"));
    query.addBindValue(storeStatusToString(status));
    query.addBindValue(merchantId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("切换营业状态"), QStringLiteral("STORE"),
                    store.id, storeStatusToString(store.status), storeStatusToString(status),
                    QStringLiteral("商家操作"));
    return true;
}

QList<Store> StoreService::openStores(QString *error)
{
    QList<Store> result;
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT * FROM stores WHERE status = 'OPEN' ORDER BY id"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readStore(query));
    }
    return result;
}

QList<Store> StoreService::pendingStores(QString *error)
{
    QList<Store> result;
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT * FROM stores WHERE status = 'PENDING' ORDER BY id"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readStore(query));
    }
    return result;
}

QList<Store> StoreService::allStores(QString *error)
{
    QList<Store> result;
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT * FROM stores ORDER BY id"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readStore(query));
    }
    return result;
}

bool StoreService::approveStore(int adminId, int storeId, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以审核商家");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE stores SET status = 'OPEN' WHERE id = ? AND status = 'PENDING'"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("店铺不是待审核状态");
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("审核通过商家"), QStringLiteral("STORE"),
                    storeId, QStringLiteral("PENDING"), QStringLiteral("OPEN"), QStringLiteral("管理员审核"));
    return true;
}

bool StoreService::rejectStore(int adminId, int storeId, const QString &reason, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以审核商家");
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写驳回原因");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE stores SET status = 'REJECTED' WHERE id = ? AND status = 'PENDING'"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("店铺不是待审核状态");
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("驳回商家入驻"), QStringLiteral("STORE"),
                    storeId, QStringLiteral("PENDING"), QStringLiteral("REJECTED"), reason);
    return true;
}

bool StoreService::banStore(int adminId, int storeId, const QString &reason, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以封禁店铺");
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写封禁原因");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE stores SET status = 'BANNED' WHERE id = ? AND status <> 'BANNED'"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("店铺已处于封禁状态");
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("封禁店铺"), QStringLiteral("STORE"),
                    storeId, QString(), QStringLiteral("BANNED"), reason);
    return true;
}

bool StoreService::unbanStore(int adminId, int storeId, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以解封店铺");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE stores SET status = 'OPEN' WHERE id = ? AND status = 'BANNED'"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("店铺不是封禁状态");
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("解封店铺"), QStringLiteral("STORE"),
                    storeId, QStringLiteral("BANNED"), QStringLiteral("OPEN"), QStringLiteral("管理员操作"));
    return true;
}
