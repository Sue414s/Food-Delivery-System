#include "RefundService.h"
#include "../core/DatabaseManager.h"
#include "LogService.h"
#include "OrderService.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const QString kRefundSelect =
    QStringLiteral("SELECT r.*, o.order_no, s.name AS store_name, u.name AS customer_name "
                   "FROM refund_requests r JOIN orders o ON o.id = r.order_id "
                   "JOIN stores s ON s.id = o.store_id JOIN users u ON u.id = r.customer_id ");
}

RefundRequest RefundService::readRefund(const QSqlQuery &query)
{
    RefundRequest request;
    request.id = query.value(QStringLiteral("id")).toInt();
    request.orderId = query.value(QStringLiteral("order_id")).toInt();
    request.customerId = query.value(QStringLiteral("customer_id")).toInt();
    request.orderNo = query.value(QStringLiteral("order_no")).toString();
    request.storeName = query.value(QStringLiteral("store_name")).toString();
    request.customerName = query.value(QStringLiteral("customer_name")).toString();
    request.reason = query.value(QStringLiteral("reason")).toString();
    request.status = refundStatusFromString(query.value(QStringLiteral("status")).toString());
    request.goodsRefund = query.value(QStringLiteral("goods_refund")).toDouble();
    request.deliveryRefund = query.value(QStringLiteral("delivery_refund")).toDouble();
    request.platformCost = query.value(QStringLiteral("platform_cost")).toDouble();
    request.riderCompensation = query.value(QStringLiteral("rider_compensation")).toDouble();
    request.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(),
                                              QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    request.reviewedAt = QDateTime::fromString(query.value(QStringLiteral("reviewed_at")).toString(),
                                               QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return request;
}

bool RefundService::reviewerOwnsRefund(int reviewerId, Role role, int orderId)
{
    QSqlQuery roleQuery(DatabaseManager::instance().db());
    roleQuery.prepare(QStringLiteral("SELECT role, status FROM users WHERE id = ?"));
    roleQuery.addBindValue(reviewerId);
    if (!roleQuery.exec() || !roleQuery.next()
        || roleQuery.value(1).toString() != QStringLiteral("ACTIVE")
        || roleFromString(roleQuery.value(0).toString()) != role) {
        return false;
    }
    if (role == Role::Admin) {
        return true;
    }
    if (role != Role::Merchant) {
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM orders o JOIN stores s ON s.id = o.store_id "
        "WHERE o.id = ? AND s.merchant_id = ?"));
    query.addBindValue(orderId);
    query.addBindValue(reviewerId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

bool RefundService::applyRefund(int customerId, int orderId, const QString &reason, QString &error)
{
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写退款原因");
        return false;
    }
    QSqlQuery owner(DatabaseManager::instance().db());
    owner.prepare(QStringLiteral("SELECT COUNT(*) FROM orders WHERE id = ? AND customer_id = ?"));
    owner.addBindValue(orderId);
    owner.addBindValue(customerId);
    if (!owner.exec() || !owner.next() || owner.value(0).toInt() == 0) {
        error = QStringLiteral("只能对自己的订单申请退款");
        return false;
    }
    OrderService orderService;
    Order order = orderService.orderById(orderId, &error);
    if (order.id == 0) {
        return false;
    }
    if (order.status == OrderStatus::PendingAccept || order.status == OrderStatus::Completed
        || order.status == OrderStatus::Refunded) {
        error = QStringLiteral("当前订单状态不能申请退款");
        return false;
    }
    QSqlQuery existing(DatabaseManager::instance().db());
    existing.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM refund_requests WHERE order_id = ? AND status IN ('PENDING','APPROVED')"));
    existing.addBindValue(orderId);
    if (!existing.exec() || !existing.next()) {
        error = existing.lastError().text();
        return false;
    }
    if (existing.value(0).toInt() > 0) {
        error = QStringLiteral("该订单已有处理中或已通过的退款申请");
        return false;
    }

    QSqlQuery taskQuery(DatabaseManager::instance().db());
    taskQuery.prepare(QStringLiteral("SELECT status FROM delivery_tasks WHERE order_id = ?"));
    taskQuery.addBindValue(orderId);
    QString deliveryStatus;
    if (taskQuery.exec() && taskQuery.next()) {
        deliveryStatus = taskQuery.value(0).toString();
    }

    double deliveryRefund = order.deliveryFee;
    double platformCost = 0.0;
    double riderCompensation = 0.0;
    if (order.status == OrderStatus::Delivered || deliveryStatus == QStringLiteral("PICKED_UP")
        || deliveryStatus == QStringLiteral("DELIVERED")) {
        deliveryRefund = 0.0;
        riderCompensation = order.deliveryFee;
    } else if (order.status == OrderStatus::Delivering) {
        platformCost = order.deliveryFee;
        riderCompensation = order.deliveryFee;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO refund_requests(order_id, customer_id, reason, status, goods_refund, "
        "delivery_refund, platform_cost, rider_compensation, created_at) "
        "VALUES(?, ?, ?, 'PENDING', ?, ?, ?, ?, ?)"));
    query.addBindValue(orderId);
    query.addBindValue(customerId);
    query.addBindValue(reason);
    query.addBindValue(order.itemTotal);
    query.addBindValue(deliveryRefund);
    query.addBindValue(platformCost);
    query.addBindValue(riderCompensation);
    query.addBindValue(DatabaseManager::nowText());
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    const int requestId = DatabaseManager::instance().lastInsertId();
    LogService::log(customerId, Role::Customer, QStringLiteral("申请退款"), QStringLiteral("REFUND"),
                    requestId, QString(), QStringLiteral("PENDING"), reason);
    return true;
}

QList<RefundRequest> RefundService::merchantRefunds(int merchantId, QString *error)
{
    QList<RefundRequest> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(kRefundSelect + QStringLiteral("WHERE s.merchant_id = ? ORDER BY r.id DESC"));
    query.addBindValue(merchantId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readRefund(query));
    }
    return result;
}

QList<RefundRequest> RefundService::allRefunds(QString *error)
{
    QList<RefundRequest> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(kRefundSelect + QStringLiteral("ORDER BY r.id DESC"));
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readRefund(query));
    }
    return result;
}

bool RefundService::reviewRefund(int reviewerId, Role reviewerRole, int requestId,
                                 bool approve, const QString &comment, QString &error)
{
    QSqlQuery requestQuery(DatabaseManager::instance().db());
    requestQuery.prepare(QStringLiteral("SELECT * FROM refund_requests WHERE id = ?"));
    requestQuery.addBindValue(requestId);
    if (!requestQuery.exec() || !requestQuery.next()) {
        error = QStringLiteral("退款申请不存在");
        return false;
    }
    if (requestQuery.value(QStringLiteral("status")).toString() != QStringLiteral("PENDING")) {
        error = QStringLiteral("退款申请已处理");
        return false;
    }
    const int orderId = requestQuery.value(QStringLiteral("order_id")).toInt();
    if (!reviewerOwnsRefund(reviewerId, reviewerRole, orderId)) {
        error = QStringLiteral("没有权限审核该退款申请");
        return false;
    }
    const double goodsRefund = requestQuery.value(QStringLiteral("goods_refund")).toDouble();
    const double deliveryRefund = requestQuery.value(QStringLiteral("delivery_refund")).toDouble();
    const double platformCost = requestQuery.value(QStringLiteral("platform_cost")).toDouble();
    const double riderCompensation = requestQuery.value(QStringLiteral("rider_compensation")).toDouble();
    const QString reason = requestQuery.value(QStringLiteral("reason")).toString();

    OrderService orderService;
    Order order = orderService.orderById(orderId, &error);
    if (order.id == 0) {
        return false;
    }

    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }

    QSqlQuery updateRequest(database);
    updateRequest.prepare(QStringLiteral(
        "UPDATE refund_requests SET status = ?, reviewed_at = ? WHERE id = ? AND status = 'PENDING'"));
    updateRequest.addBindValue(approve ? QStringLiteral("APPROVED") : QStringLiteral("REJECTED"));
    updateRequest.addBindValue(DatabaseManager::nowText());
    updateRequest.addBindValue(requestId);
    if (!updateRequest.exec() || updateRequest.numRowsAffected() == 0) {
        error = QStringLiteral("退款申请状态已变化");
        database.rollback();
        return false;
    }

    if (approve) {
        QSqlQuery orderUpdate(database);
        orderUpdate.prepare(QStringLiteral(
            "UPDATE orders SET status = 'REFUNDED' WHERE id = ? AND status NOT IN ('COMPLETED','REFUNDED')"));
        orderUpdate.addBindValue(orderId);
        if (!orderUpdate.exec() || orderUpdate.numRowsAffected() == 0) {
            error = QStringLiteral("订单状态已变化，无法退款");
            database.rollback();
            return false;
        }
        if (order.status != OrderStatus::Delivered) {
            if (!orderService.restoreStock(orderId, error)) {
                database.rollback();
                return false;
            }
        }
        if (!orderService.createRefundRecord(orderId, goodsRefund, deliveryRefund,
                                             platformCost, riderCompensation, reason, error)) {
            database.rollback();
            return false;
        }
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(reviewerId, reviewerRole,
                    approve ? QStringLiteral("同意退款") : QStringLiteral("驳回退款"),
                    QStringLiteral("REFUND"), requestId, QStringLiteral("PENDING"),
                    approve ? QStringLiteral("APPROVED") : QStringLiteral("REJECTED"), comment);
    return true;
}
