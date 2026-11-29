#include "DeliveryService.h"
#include "../core/DatabaseManager.h"
#include "LogService.h"
#include "OrderService.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const QString kTaskSelect =
    QStringLiteral("SELECT t.*, o.order_no, s.name AS store_name, u.name AS customer_name, "
                   "o.address_snapshot AS address, o.delivery_fee "
                   "FROM delivery_tasks t JOIN orders o ON o.id = t.order_id "
                   "JOIN stores s ON s.id = o.store_id JOIN users u ON u.id = o.customer_id ");
}

DeliveryTask DeliveryService::readTask(const QSqlQuery &query)
{
    DeliveryTask task;
    task.id = query.value(QStringLiteral("id")).toInt();
    task.orderId = query.value(QStringLiteral("order_id")).toInt();
    task.riderId = query.value(QStringLiteral("rider_id")).toInt();
    task.status = deliveryStatusFromString(query.value(QStringLiteral("status")).toString());
    task.failureCount = query.value(QStringLiteral("failure_count")).toInt();
    task.assignedAt = QDateTime::fromString(query.value(QStringLiteral("assigned_at")).toString(),
                                            QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    task.pickedAt = QDateTime::fromString(query.value(QStringLiteral("picked_at")).toString(),
                                          QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    task.deliveredAt = QDateTime::fromString(query.value(QStringLiteral("delivered_at")).toString(),
                                             QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    task.orderNo = query.value(QStringLiteral("order_no")).toString();
    task.storeName = query.value(QStringLiteral("store_name")).toString();
    task.customerName = query.value(QStringLiteral("customer_name")).toString();
    task.address = query.value(QStringLiteral("address")).toString();
    task.deliveryFee = query.value(QStringLiteral("delivery_fee")).toDouble();
    return task;
}

bool DeliveryService::isRole(int userId, Role role)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT role, status FROM users WHERE id = ?"));
    query.addBindValue(userId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    return query.value(1).toString() == QStringLiteral("ACTIVE")
        && query.value(0).toString() == roleToString(role);
}

QList<DeliveryTask> DeliveryService::availableTasks(QString *error)
{
    QList<DeliveryTask> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(kTaskSelect + QStringLiteral(
        "WHERE t.status = 'WAITING' AND o.status = 'PENDING_DELIVERY' ORDER BY t.id"));
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readTask(query));
    }
    return result;
}

QList<DeliveryTask> DeliveryService::riderTasks(int riderId, bool activeOnly, QString *error)
{
    QList<DeliveryTask> result;
    QSqlQuery query(DatabaseManager::instance().db());
    QString sql = kTaskSelect + QStringLiteral("WHERE t.rider_id = ? ");
    if (activeOnly) {
        sql += QStringLiteral("AND t.status IN ('ASSIGNED','PICKED_UP') ");
    }
    sql += QStringLiteral("ORDER BY t.id DESC");
    query.prepare(sql);
    query.addBindValue(riderId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readTask(query));
    }
    return result;
}

bool DeliveryService::grabTask(int riderId, int taskId, QString &error)
{
    if (!isRole(riderId, Role::Rider)) {
        error = QStringLiteral("只有配送人员可以抢单");
        return false;
    }
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    QSqlQuery taskQuery(database);
    taskQuery.prepare(QStringLiteral(
        "SELECT t.order_id FROM delivery_tasks t JOIN orders o ON o.id = t.order_id "
        "WHERE t.id = ? AND t.status = 'WAITING' AND o.status = 'PENDING_DELIVERY'"));
    taskQuery.addBindValue(taskId);
    if (!taskQuery.exec() || !taskQuery.next()) {
        error = QStringLiteral("该配送单已被抢走或不可用");
        database.rollback();
        return false;
    }
    const int orderId = taskQuery.value(0).toInt();
    QSqlQuery updateTask(database);
    updateTask.prepare(QStringLiteral(
        "UPDATE delivery_tasks SET status = 'ASSIGNED', rider_id = ?, assigned_at = ? "
        "WHERE id = ? AND status = 'WAITING'"));
    updateTask.addBindValue(riderId);
    updateTask.addBindValue(DatabaseManager::nowText());
    updateTask.addBindValue(taskId);
    if (!updateTask.exec() || updateTask.numRowsAffected() == 0) {
        error = QStringLiteral("抢单失败，请刷新后重试");
        database.rollback();
        return false;
    }
    QSqlQuery updateOrder(database);
    updateOrder.prepare(QStringLiteral(
        "UPDATE orders SET status = 'DELIVERING' WHERE id = ? AND status = 'PENDING_DELIVERY'"));
    updateOrder.addBindValue(orderId);
    if (!updateOrder.exec() || updateOrder.numRowsAffected() == 0) {
        error = QStringLiteral("订单状态已变化");
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(riderId, Role::Rider, QStringLiteral("骑手抢单"), QStringLiteral("DELIVERY"),
                    taskId, QStringLiteral("WAITING"), QStringLiteral("ASSIGNED"), QString());
    return true;
}

bool DeliveryService::assignRider(int adminId, int taskId, int riderId, QString &error)
{
    if (!isRole(adminId, Role::Admin)) {
        error = QStringLiteral("只有管理员可以指派骑手");
        return false;
    }
    if (!isRole(riderId, Role::Rider)) {
        error = QStringLiteral("目标账号不是配送人员");
        return false;
    }
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    QSqlQuery taskQuery(database);
    taskQuery.prepare(QStringLiteral(
        "SELECT t.order_id FROM delivery_tasks t JOIN orders o ON o.id = t.order_id "
        "WHERE t.id = ? AND t.status = 'WAITING' AND o.status = 'PENDING_DELIVERY'"));
    taskQuery.addBindValue(taskId);
    if (!taskQuery.exec() || !taskQuery.next()) {
        error = QStringLiteral("配送单不可指派");
        database.rollback();
        return false;
    }
    const int orderId = taskQuery.value(0).toInt();
    QSqlQuery updateTask(database);
    updateTask.prepare(QStringLiteral(
        "UPDATE delivery_tasks SET status = 'ASSIGNED', rider_id = ?, assigned_at = ? WHERE id = ?"));
    updateTask.addBindValue(riderId);
    updateTask.addBindValue(DatabaseManager::nowText());
    updateTask.addBindValue(taskId);
    if (!updateTask.exec()) {
        error = updateTask.lastError().text();
        database.rollback();
        return false;
    }
    QSqlQuery updateOrder(database);
    updateOrder.prepare(QStringLiteral(
        "UPDATE orders SET status = 'DELIVERING' WHERE id = ? AND status = 'PENDING_DELIVERY'"));
    updateOrder.addBindValue(orderId);
    if (!updateOrder.exec() || updateOrder.numRowsAffected() == 0) {
        error = QStringLiteral("订单状态已变化");
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("管理员指派骑手"), QStringLiteral("DELIVERY"),
                    taskId, QStringLiteral("WAITING"), QStringLiteral("ASSIGNED"), QString());
    return true;
}

bool DeliveryService::pickUp(int riderId, int taskId, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE delivery_tasks SET status = 'PICKED_UP', picked_at = ? "
        "WHERE id = ? AND rider_id = ? AND status = 'ASSIGNED'"));
    query.addBindValue(DatabaseManager::nowText());
    query.addBindValue(taskId);
    query.addBindValue(riderId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("只能对自己已接单的配送单取餐");
        return false;
    }
    LogService::log(riderId, Role::Rider, QStringLiteral("骑手取餐"), QStringLiteral("DELIVERY"),
                    taskId, QStringLiteral("ASSIGNED"), QStringLiteral("PICKED_UP"), QString());
    return true;
}

bool DeliveryService::deliver(int riderId, int taskId, QString &error)
{
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    QSqlQuery taskQuery(database);
    taskQuery.prepare(QStringLiteral(
        "SELECT order_id FROM delivery_tasks WHERE id = ? AND rider_id = ? AND status = 'PICKED_UP'"));
    taskQuery.addBindValue(taskId);
    taskQuery.addBindValue(riderId);
    if (!taskQuery.exec() || !taskQuery.next()) {
        error = QStringLiteral("未取餐不能送达，或配送单不属于你");
        database.rollback();
        return false;
    }
    const int orderId = taskQuery.value(0).toInt();
    QSqlQuery taskUpdate(database);
    taskUpdate.prepare(QStringLiteral(
        "UPDATE delivery_tasks SET status = 'DELIVERED', delivered_at = ? WHERE id = ?"));
    taskUpdate.addBindValue(DatabaseManager::nowText());
    taskUpdate.addBindValue(taskId);
    if (!taskUpdate.exec()) {
        error = taskUpdate.lastError().text();
        database.rollback();
        return false;
    }
    QSqlQuery orderUpdate(database);
    orderUpdate.prepare(QStringLiteral(
        "UPDATE orders SET status = 'DELIVERED' WHERE id = ? AND status = 'DELIVERING'"));
    orderUpdate.addBindValue(orderId);
    if (!orderUpdate.exec() || orderUpdate.numRowsAffected() == 0) {
        error = QStringLiteral("订单状态已变化");
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(riderId, Role::Rider, QStringLiteral("骑手送达"), QStringLiteral("DELIVERY"),
                    taskId, QStringLiteral("PICKED_UP"), QStringLiteral("DELIVERED"), QString());
    return true;
}

bool DeliveryService::reportFailure(int riderId, int taskId, const QString &reason, QString &error)
{
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写配送失败原因");
        return false;
    }
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    QSqlQuery taskQuery(database);
    taskQuery.prepare(QStringLiteral(
        "SELECT order_id, failure_count FROM delivery_tasks "
        "WHERE id = ? AND rider_id = ? AND status IN ('ASSIGNED','PICKED_UP')"));
    taskQuery.addBindValue(taskId);
    taskQuery.addBindValue(riderId);
    if (!taskQuery.exec() || !taskQuery.next()) {
        error = QStringLiteral("配送单不可上报失败");
        database.rollback();
        return false;
    }
    const int orderId = taskQuery.value(0).toInt();
    const int failureCount = taskQuery.value(1).toInt() + 1;
    OrderService orderService;
    Order order = orderService.orderById(orderId, &error);
    if (order.id == 0) {
        database.rollback();
        return false;
    }

    if (failureCount >= 3) {
        QSqlQuery taskUpdate(database);
        taskUpdate.prepare(QStringLiteral(
            "UPDATE delivery_tasks SET status = 'FAILED', failure_count = ? WHERE id = ?"));
        taskUpdate.addBindValue(failureCount);
        taskUpdate.addBindValue(taskId);
        if (!taskUpdate.exec()) {
            error = taskUpdate.lastError().text();
            database.rollback();
            return false;
        }
        QSqlQuery orderUpdate(database);
        orderUpdate.prepare(QStringLiteral(
            "UPDATE orders SET status = 'REFUNDED' WHERE id = ? AND status = 'DELIVERING'"));
        orderUpdate.addBindValue(orderId);
        if (!orderUpdate.exec() || orderUpdate.numRowsAffected() == 0) {
            error = QStringLiteral("订单状态已变化");
            database.rollback();
            return false;
        }
        if (!orderService.restoreStock(orderId, error)
            || !orderService.createRefundRecord(orderId, order.itemTotal, order.deliveryFee,
                                                order.deliveryFee, order.deliveryFee,
                                                QStringLiteral("第 3 次配送失败自动退款"), error)) {
            database.rollback();
            return false;
        }
        if (!database.commit()) {
            error = database.lastError().text();
            return false;
        }
        LogService::log(riderId, Role::Rider, QStringLiteral("配送失败"), QStringLiteral("DELIVERY"),
                        taskId, QStringLiteral("DELIVERING"), QStringLiteral("FAILED"), reason);
        return true;
    }

    QSqlQuery taskUpdate(database);
    taskUpdate.prepare(QStringLiteral(
        "UPDATE delivery_tasks SET status = 'WAITING', rider_id = NULL, failure_count = ?, "
        "assigned_at = '', picked_at = '' WHERE id = ?"));
    taskUpdate.addBindValue(failureCount);
    taskUpdate.addBindValue(taskId);
    if (!taskUpdate.exec()) {
        error = taskUpdate.lastError().text();
        database.rollback();
        return false;
    }
    QSqlQuery orderUpdate(database);
    orderUpdate.prepare(QStringLiteral(
        "UPDATE orders SET status = 'PENDING_DELIVERY' WHERE id = ? AND status = 'DELIVERING'"));
    orderUpdate.addBindValue(orderId);
    if (!orderUpdate.exec() || orderUpdate.numRowsAffected() == 0) {
        error = QStringLiteral("订单状态已变化");
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(riderId, Role::Rider, QStringLiteral("配送失败重派"), QStringLiteral("DELIVERY"),
                    taskId, QStringLiteral("DELIVERING"), QStringLiteral("PENDING_DELIVERY"), reason);
    return true;
}
