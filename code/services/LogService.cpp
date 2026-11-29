#include "LogService.h"
#include "../core/DatabaseManager.h"
#include "../core/Security.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
OperationLog readLog(const QSqlQuery &query)
{
    OperationLog log;
    log.id = query.value(QStringLiteral("id")).toInt();
    log.operatorId = query.value(QStringLiteral("operator_id")).toInt();
    log.operatorName = query.value(QStringLiteral("operator_name")).toString();
    log.operatorRole = roleFromString(query.value(QStringLiteral("operator_role")).toString());
    log.action = query.value(QStringLiteral("action")).toString();
    log.objectType = query.value(QStringLiteral("object_type")).toString();
    log.objectId = query.value(QStringLiteral("object_id")).toInt();
    log.beforeValue = query.value(QStringLiteral("before_value")).toString();
    log.afterValue = query.value(QStringLiteral("after_value")).toString();
    log.reason = query.value(QStringLiteral("reason")).toString();
    log.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(),
                                          QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return log;
}
}

bool LogService::log(int operatorId, Role role, const QString &action, const QString &objectType,
                     int objectId, const QString &beforeValue, const QString &afterValue,
                     const QString &reason, QString *error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO operation_logs(operator_id, operator_role, action, object_type, object_id, "
        "before_value, after_value, reason, created_at) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(operatorId);
    query.addBindValue(roleToString(role));
    query.addBindValue(action);
    query.addBindValue(objectType);
    query.addBindValue(objectId);
    query.addBindValue(beforeValue);
    query.addBindValue(afterValue);
    query.addBindValue(reason);
    query.addBindValue(DatabaseManager::nowText());
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return false;
    }
    return true;
}

QList<OperationLog> LogService::logs(int limit, QString *error)
{
    QList<OperationLog> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT l.*, COALESCE(u.name, '系统') AS operator_name "
        "FROM operation_logs l LEFT JOIN users u ON u.id = l.operator_id "
        "ORDER BY l.id DESC LIMIT ?"));
    query.addBindValue(limit);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readLog(query));
    }
    return result;
}

QList<OperationLog> LogService::logsForMerchant(int merchantId, int limit, QString *error)
{
    QList<OperationLog> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT l.*, COALESCE(u.name, '系统') AS operator_name "
        "FROM operation_logs l LEFT JOIN users u ON u.id = l.operator_id "
        "WHERE l.operator_id = ? OR (l.object_type = 'STORE' AND l.object_id = "
        "(SELECT id FROM stores WHERE merchant_id = ?)) "
        "ORDER BY l.id DESC LIMIT ?"));
    query.addBindValue(merchantId);
    query.addBindValue(merchantId);
    query.addBindValue(limit);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readLog(query));
    }
    return result;
}
