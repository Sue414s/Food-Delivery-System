#include "OrderService.h"
#include "../core/DatabaseManager.h"
#include "CartService.h"
#include "LogService.h"
#include "MenuService.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const QString kOrderSelect =
    QStringLiteral("SELECT o.*, s.name AS store_name, u.name AS customer_name "
                   "FROM orders o JOIN stores s ON s.id = o.store_id "
                   "JOIN users u ON u.id = o.customer_id ");
}

Order OrderService::readOrder(const QSqlQuery &query)
{
    Order order;
    order.id = query.value(QStringLiteral("id")).toInt();
    order.orderNo = query.value(QStringLiteral("order_no")).toString();
    order.customerId = query.value(QStringLiteral("customer_id")).toInt();
    order.storeId = query.value(QStringLiteral("store_id")).toInt();
    order.storeName = query.value(QStringLiteral("store_name")).toString();
    order.customerName = query.value(QStringLiteral("customer_name")).toString();
    order.addressSnapshot = query.value(QStringLiteral("address_snapshot")).toString();
    order.remark = query.value(QStringLiteral("remark")).toString();
    order.itemTotal = query.value(QStringLiteral("item_total")).toDouble();
    order.deliveryFee = query.value(QStringLiteral("delivery_fee")).toDouble();
    order.totalAmount = query.value(QStringLiteral("total_amount")).toDouble();
    order.status = orderStatusFromString(query.value(QStringLiteral("status")).toString());
    order.requestId = query.value(QStringLiteral("request_id")).toString();
    order.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(),
                                            QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    order.acceptedAt = QDateTime::fromString(query.value(QStringLiteral("accepted_at")).toString(),
                                             QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    order.completedAt = QDateTime::fromString(query.value(QStringLiteral("completed_at")).toString(),
                                              QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return order;
}

bool OrderService::merchantOwnsOrder(int merchantId, int orderId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM orders o JOIN stores s ON s.id = o.store_id "
        "WHERE o.id = ? AND s.merchant_id = ?"));
    query.addBindValue(orderId);
    query.addBindValue(merchantId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

bool OrderService::customerOwnsOrder(int customerId, int orderId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM orders WHERE id = ? AND customer_id = ?"));
    query.addBindValue(orderId);
    query.addBindValue(customerId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

QString OrderService::generateOrderNo()
{
    const QString prefix = QStringLiteral("ORD") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmss"));
    for (int i = 0; i < 10; ++i) {
        const int suffix = QRandomGenerator::global()->bounded(1000);
        const QString orderNo = prefix + QStringLiteral("%1").arg(suffix, 3, 10, QLatin1Char('0'));
        QSqlQuery query(DatabaseManager::instance().db());
        query.prepare(QStringLiteral("SELECT COUNT(*) FROM orders WHERE order_no = ?"));
        query.addBindValue(orderNo);
        if (query.exec() && query.next() && query.value(0).toInt() == 0) {
            return orderNo;
        }
    }
    return prefix + QString::number(QRandomGenerator::global()->generate());
}

bool OrderService::updateStatus(int orderId, OrderStatus from, OrderStatus to,
                                const QString &errorMessage, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE orders SET status = ? WHERE id = ? AND status = ?"));
    query.addBindValue(orderStatusToString(to));
    query.addBindValue(orderId);
    query.addBindValue(orderStatusToString(from));
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = errorMessage;
        return false;
    }
    return true;
}

bool OrderService::placeOrder(int customerId, int storeId, int addressId, const QString &remark,
                              const QString &requestId, Order &order, QString &error)
{
    const QString normalizedRequest = requestId.trimmed();
    if (normalizedRequest.isEmpty()) {
        error = QStringLiteral("请求标识不能为空");
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT id FROM orders WHERE request_id = ?"));
    duplicate.addBindValue(normalizedRequest);
    if (!duplicate.exec()) {
        error = duplicate.lastError().text();
        return false;
    }
    if (duplicate.next()) {
        order = orderById(duplicate.value(0).toInt(), &error);
        return order.id > 0;
    }

    QSqlQuery addressQuery(DatabaseManager::instance().db());
    addressQuery.prepare(QStringLiteral(
        "SELECT contact, phone, detail FROM addresses WHERE id = ? AND customer_id = ?"));
    addressQuery.addBindValue(addressId);
    addressQuery.addBindValue(customerId);
    if (!addressQuery.exec() || !addressQuery.next()) {
        error = QStringLiteral("收货地址不存在，请重新选择");
        return false;
    }
    const QString addressSnapshot = QStringLiteral("%1 %2 / %3")
                                        .arg(addressQuery.value(0).toString(),
                                             addressQuery.value(1).toString(),
                                             addressQuery.value(2).toString());

    QSqlQuery storeQuery(DatabaseManager::instance().db());
    storeQuery.prepare(QStringLiteral("SELECT name, delivery_fee, status FROM stores WHERE id = ?"));
    storeQuery.addBindValue(storeId);
    if (!storeQuery.exec() || !storeQuery.next()) {
        error = QStringLiteral("店铺不存在");
        return false;
    }
    if (storeQuery.value(2).toString() != QStringLiteral("OPEN")) {
        error = QStringLiteral("店铺当前不在营业中，无法下单");
        return false;
    }
    const double deliveryFee = storeQuery.value(1).toDouble();

    CartService cartService;
    QList<CartItem> items;
    if (!cartService.loadCart(customerId, storeId, items, error)) {
        return false;
    }
    if (items.isEmpty()) {
        error = QStringLiteral("购物车为空");
        return false;
    }
    double itemTotal = 0.0;
    for (const CartItem &item : items) {
        if (item.status != DishStatus::OnShelf || item.stock < item.quantity) {
            error = QStringLiteral("菜品 %1 已下架或库存不足").arg(item.dishName);
            return false;
        }
        itemTotal += item.price * item.quantity;
    }

    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    const QString orderNo = generateOrderNo();
    QSqlQuery insertOrder(database);
    insertOrder.prepare(QStringLiteral(
        "INSERT INTO orders(order_no, customer_id, store_id, address_snapshot, remark, item_total, "
        "delivery_fee, total_amount, status, request_id, created_at, accepted_at, completed_at) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?, 'PENDING_ACCEPT', ?, ?, '', '')"));
    insertOrder.addBindValue(orderNo);
    insertOrder.addBindValue(customerId);
    insertOrder.addBindValue(storeId);
    insertOrder.addBindValue(addressSnapshot);
    insertOrder.addBindValue(remark.isNull() ? QStringLiteral("") : remark);
    insertOrder.addBindValue(itemTotal);
    insertOrder.addBindValue(deliveryFee);
    insertOrder.addBindValue(itemTotal + deliveryFee);
    insertOrder.addBindValue(normalizedRequest);
    insertOrder.addBindValue(DatabaseManager::nowText());
    if (!insertOrder.exec()) {
        error = insertOrder.lastError().text();
        database.rollback();
        return false;
    }
    const int orderId = DatabaseManager::instance().lastInsertId();

    MenuService menuService;
    for (const CartItem &item : items) {
        QSqlQuery insertItem(database);
        insertItem.prepare(QStringLiteral(
            "INSERT INTO order_items(order_id, dish_id, dish_name, unit_price, quantity, subtotal) "
            "VALUES(?, ?, ?, ?, ?, ?)"));
        insertItem.addBindValue(orderId);
        insertItem.addBindValue(item.dishId);
        insertItem.addBindValue(item.dishName);
        insertItem.addBindValue(item.price);
        insertItem.addBindValue(item.quantity);
        insertItem.addBindValue(item.price * item.quantity);
        if (!insertItem.exec()) {
            error = insertItem.lastError().text();
            database.rollback();
            return false;
        }
        if (!menuService.decreaseStock(item.dishId, item.quantity, error)) {
            database.rollback();
            return false;
        }
    }
    QSqlQuery clearItems(database);
    clearItems.prepare(QStringLiteral(
        "DELETE FROM cart_items WHERE cart_id = (SELECT id FROM carts WHERE customer_id = ?)"));
    clearItems.addBindValue(customerId);
    if (!clearItems.exec()) {
        error = clearItems.lastError().text();
        database.rollback();
        return false;
    }
    QSqlQuery clearCart(database);
    clearCart.prepare(QStringLiteral("DELETE FROM carts WHERE customer_id = ?"));
    clearCart.addBindValue(customerId);
    if (!clearCart.exec()) {
        error = clearCart.lastError().text();
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(customerId, Role::Customer, QStringLiteral("提交订单"), QStringLiteral("ORDER"),
                    orderId, QString(), orderNo, QStringLiteral("模拟支付成功"));
    order = orderById(orderId, &error);
    return order.id > 0;
}

QList<Order> OrderService::customerOrders(int customerId, QString *error)
{
    QList<Order> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(kOrderSelect + QStringLiteral("WHERE o.customer_id = ? ORDER BY o.id DESC"));
    query.addBindValue(customerId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readOrder(query));
    }
    return result;
}

QList<Order> OrderService::merchantOrders(int merchantId, const QString &statusFilter, QString *error)
{
    QList<Order> result;
    QSqlQuery query(DatabaseManager::instance().db());
    QString sql = kOrderSelect + QStringLiteral("WHERE s.merchant_id = ? ");
    if (!statusFilter.isEmpty()) {
        sql += QStringLiteral("AND o.status = ? ");
    }
    sql += QStringLiteral("ORDER BY o.id DESC");
    query.prepare(sql);
    query.addBindValue(merchantId);
    if (!statusFilter.isEmpty()) {
        query.addBindValue(statusFilter);
    }
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readOrder(query));
    }
    return result;
}

QList<Order> OrderService::allOrders(const QString &statusFilter, QString *error)
{
    QList<Order> result;
    QSqlQuery query(DatabaseManager::instance().db());
    QString sql = kOrderSelect;
    if (!statusFilter.isEmpty()) {
        sql += QStringLiteral("WHERE o.status = ? ");
    }
    sql += QStringLiteral("ORDER BY o.id DESC");
    query.prepare(sql);
    if (!statusFilter.isEmpty()) {
        query.addBindValue(statusFilter);
    }
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readOrder(query));
    }
    return result;
}

Order OrderService::orderById(int orderId, QString *error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(kOrderSelect + QStringLiteral("WHERE o.id = ?"));
    query.addBindValue(orderId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return Order();
    }
    if (!query.next()) {
        if (error) {
            *error = QStringLiteral("订单不存在");
        }
        return Order();
    }
    return readOrder(query);
}

bool OrderService::acceptOrder(int merchantId, int orderId, QString &error)
{
    if (!merchantOwnsOrder(merchantId, orderId)) {
        error = QStringLiteral("只能处理本店订单");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE orders SET status = 'PREPARING', accepted_at = ? "
        "WHERE id = ? AND status = 'PENDING_ACCEPT'"));
    query.addBindValue(DatabaseManager::nowText());
    query.addBindValue(orderId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("订单不是待接单状态");
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("商家接单"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("PENDING_ACCEPT"), QStringLiteral("PREPARING"), QString());
    return true;
}

bool OrderService::rejectOrder(int merchantId, int orderId, const QString &reason, QString &error)
{
    if (!merchantOwnsOrder(merchantId, orderId)) {
        error = QStringLiteral("只能处理本店订单");
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写拒单原因");
        return false;
    }
    Order order = orderById(orderId, &error);
    if (order.id == 0) {
        return false;
    }
    if (order.status != OrderStatus::PendingAccept) {
        error = QStringLiteral("订单不是待接单状态");
        return false;
    }
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    if (!updateStatus(orderId, OrderStatus::PendingAccept, OrderStatus::Refunded,
                      QStringLiteral("订单不是待接单状态"), error)) {
        database.rollback();
        return false;
    }
    if (!restoreStock(orderId, error)) {
        database.rollback();
        return false;
    }
    if (!createRefundRecord(orderId, order.itemTotal, order.deliveryFee, 0, 0, reason, error)) {
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("商家拒单"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("PENDING_ACCEPT"), QStringLiteral("REFUNDED"), reason);
    return true;
}

bool OrderService::finishPreparing(int merchantId, int orderId, QString &error)
{
    if (!merchantOwnsOrder(merchantId, orderId)) {
        error = QStringLiteral("只能处理本店订单");
        return false;
    }
    if (!updateStatus(orderId, OrderStatus::Preparing, OrderStatus::PendingDelivery,
                      QStringLiteral("订单不是制作中状态"), error)) {
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("制作完成"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("PREPARING"), QStringLiteral("PENDING_DELIVERY"), QString());
    return true;
}

bool OrderService::requestDelivery(int merchantId, int orderId, QString &error)
{
    if (!merchantOwnsOrder(merchantId, orderId)) {
        error = QStringLiteral("只能处理本店订单");
        return false;
    }
    Order order = orderById(orderId, &error);
    if (order.id == 0) {
        return false;
    }
    if (order.status != OrderStatus::PendingDelivery) {
        error = QStringLiteral("订单不是待配送状态");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "INSERT OR IGNORE INTO delivery_tasks(order_id, rider_id, status, failure_count) "
        "VALUES(?, NULL, 'WAITING', 0)"));
    query.addBindValue(orderId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("发起配送"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("PENDING_DELIVERY"), QStringLiteral("PENDING_DELIVERY"),
                    QStringLiteral("订单进入配送池"));
    return true;
}

bool OrderService::confirmReceipt(int customerId, int orderId, QString &error)
{
    if (!customerOwnsOrder(customerId, orderId)) {
        error = QStringLiteral("只能操作自己的订单");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE orders SET status = 'COMPLETED', completed_at = ? WHERE id = ? AND status = 'DELIVERED'"));
    query.addBindValue(DatabaseManager::nowText());
    query.addBindValue(orderId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("订单不是已送达状态");
        return false;
    }
    LogService::log(customerId, Role::Customer, QStringLiteral("确认收货"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("DELIVERED"), QStringLiteral("COMPLETED"), QString());
    return true;
}

bool OrderService::cancelOrder(int customerId, int orderId, const QString &reason, QString &error)
{
    if (!customerOwnsOrder(customerId, orderId)) {
        error = QStringLiteral("只能操作自己的订单");
        return false;
    }
    if (reason.trimmed().isEmpty()) {
        error = QStringLiteral("请填写取消原因");
        return false;
    }
    Order order = orderById(orderId, &error);
    if (order.id == 0) {
        return false;
    }
    if (order.status != OrderStatus::PendingAccept) {
        error = QStringLiteral("商家接单后请提交退款申请");
        return false;
    }
    QSqlDatabase database = DatabaseManager::instance().db();
    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    if (!updateStatus(orderId, OrderStatus::PendingAccept, OrderStatus::Refunded,
                      QStringLiteral("订单不是待接单状态"), error)) {
        database.rollback();
        return false;
    }
    if (!restoreStock(orderId, error)) {
        database.rollback();
        return false;
    }
    if (!createRefundRecord(orderId, order.itemTotal, order.deliveryFee, 0, 0, reason, error)) {
        database.rollback();
        return false;
    }
    if (!database.commit()) {
        error = database.lastError().text();
        return false;
    }
    LogService::log(customerId, Role::Customer, QStringLiteral("取消订单"), QStringLiteral("ORDER"),
                    orderId, QStringLiteral("PENDING_ACCEPT"), QStringLiteral("REFUNDED"), reason);
    return true;
}

int OrderService::autoCancelTimeout(QString *error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral(
            "SELECT id FROM orders WHERE status = 'PENDING_ACCEPT' "
            "AND datetime(created_at) <= datetime('now', 'localtime', '-10 minutes')"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return 0;
    }
    QList<int> ids;
    while (query.next()) {
        ids.append(query.value(0).toInt());
    }
    int count = 0;
    for (int orderId : ids) {
        QString detail;
        Order order = orderById(orderId, &detail);
        if (order.id == 0) {
            continue;
        }
        QSqlDatabase database = DatabaseManager::instance().db();
        if (!database.transaction()) {
            continue;
        }
        if (!updateStatus(orderId, OrderStatus::PendingAccept, OrderStatus::Refunded,
                          QStringLiteral("订单不是待接单状态"), detail)) {
            database.rollback();
            continue;
        }
        if (!restoreStock(orderId, detail)
            || !createRefundRecord(orderId, order.itemTotal, order.deliveryFee, 0, 0,
                                   QStringLiteral("超过 10 分钟未接单"), detail)) {
            database.rollback();
            continue;
        }
        if (!database.commit()) {
            continue;
        }
        LogService::log(0, Role::System, QStringLiteral("超时未接单自动退款"), QStringLiteral("ORDER"),
                        orderId, QStringLiteral("PENDING_ACCEPT"), QStringLiteral("REFUNDED"),
                        QStringLiteral("超过 10 分钟未接单"));
        ++count;
    }
    return count;
}

int OrderService::autoComplete(QString *error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral(
            "SELECT o.id FROM orders o JOIN delivery_tasks t ON t.order_id = o.id "
            "WHERE o.status = 'DELIVERED' AND t.delivered_at <> '' "
            "AND datetime(t.delivered_at) <= datetime('now', 'localtime', '-2 hours')"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return 0;
    }
    QList<int> ids;
    while (query.next()) {
        ids.append(query.value(0).toInt());
    }
    int count = 0;
    for (int orderId : ids) {
        QString detail;
        if (!updateStatus(orderId, OrderStatus::Delivered, OrderStatus::Completed,
                          QStringLiteral("订单不是已送达状态"), detail)) {
            continue;
        }
        QSqlQuery update(DatabaseManager::instance().db());
        update.prepare(QStringLiteral("UPDATE orders SET completed_at = ? WHERE id = ?"));
        update.addBindValue(DatabaseManager::nowText());
        update.addBindValue(orderId);
        update.exec();
        LogService::log(0, Role::System, QStringLiteral("超时自动确认收货"), QStringLiteral("ORDER"),
                        orderId, QStringLiteral("DELIVERED"), QStringLiteral("COMPLETED"),
                        QStringLiteral("已送达超过 2 小时"));
        ++count;
    }
    return count;
}

bool OrderService::cancelPendingForStore(int adminId, int storeId, QString &error)
{
    QSqlQuery adminQuery(DatabaseManager::instance().db());
    adminQuery.prepare(QStringLiteral("SELECT role FROM users WHERE id = ? AND status = 'ACTIVE'"));
    adminQuery.addBindValue(adminId);
    if (!adminQuery.exec() || !adminQuery.next()
        || adminQuery.value(0).toString() != QStringLiteral("ADMIN")) {
        error = QStringLiteral("只有管理员可以执行此操作");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT id FROM orders WHERE store_id = ? AND status = 'PENDING_ACCEPT'"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    QList<int> ids;
    while (query.next()) {
        ids.append(query.value(0).toInt());
    }
    for (int orderId : ids) {
        QString detail;
        Order order = orderById(orderId, &detail);
        if (order.id == 0) {
            continue;
        }
        QSqlDatabase database = DatabaseManager::instance().db();
        if (!database.transaction()) {
            continue;
        }
        if (!updateStatus(orderId, OrderStatus::PendingAccept, OrderStatus::Refunded,
                          QStringLiteral("订单不是待接单状态"), detail)
            || !restoreStock(orderId, detail)
            || !createRefundRecord(orderId, order.itemTotal, order.deliveryFee, 0, 0,
                                   QStringLiteral("店铺封禁，待接单订单自动退款"), detail)) {
            database.rollback();
            continue;
        }
        if (!database.commit()) {
            continue;
        }
        LogService::log(adminId, Role::Admin, QStringLiteral("封店自动退款"), QStringLiteral("ORDER"),
                        orderId, QStringLiteral("PENDING_ACCEPT"), QStringLiteral("REFUNDED"),
                        QStringLiteral("店铺封禁"));
    }
    return true;
}

QList<OrderItem> OrderService::itemsForOrder(int orderId, QString *error)
{
    QList<OrderItem> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT * FROM order_items WHERE order_id = ? ORDER BY id"));
    query.addBindValue(orderId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        OrderItem item;
        item.dishId = query.value(QStringLiteral("dish_id")).toInt();
        item.dishName = query.value(QStringLiteral("dish_name")).toString();
        item.unitPrice = query.value(QStringLiteral("unit_price")).toDouble();
        item.quantity = query.value(QStringLiteral("quantity")).toInt();
        item.subtotal = query.value(QStringLiteral("subtotal")).toDouble();
        result.append(item);
    }
    return result;
}

bool OrderService::restoreStock(int orderId, QString &error)
{
    QList<OrderItem> items = itemsForOrder(orderId, &error);
    MenuService menuService;
    for (const OrderItem &item : items) {
        if (!menuService.increaseStock(item.dishId, item.quantity, error)) {
            return false;
        }
    }
    return true;
}

bool OrderService::createRefundRecord(int orderId, double goodsRefund, double deliveryRefund,
                                      double platformCost, double riderCompensation,
                                      const QString &reason, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "INSERT OR IGNORE INTO refund_records(order_id, goods_refund, delivery_refund, platform_cost, "
        "rider_compensation, reason, created_at) VALUES(?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(orderId);
    query.addBindValue(goodsRefund);
    query.addBindValue(deliveryRefund);
    query.addBindValue(platformCost);
    query.addBindValue(riderCompensation);
    query.addBindValue(reason);
    query.addBindValue(DatabaseManager::nowText());
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    return true;
}

bool OrderService::hasActiveDeliveryTask(int orderId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM delivery_tasks WHERE order_id = ? AND status IN ('WAITING','ASSIGNED','PICKED_UP')"));
    query.addBindValue(orderId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}
