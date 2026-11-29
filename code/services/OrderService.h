#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QSqlQuery>
#include <QString>

class OrderService {
public:
    bool placeOrder(int customerId, int storeId, int addressId, const QString &remark,
                    const QString &requestId, Order &order, QString &error);
    QList<Order> customerOrders(int customerId, QString *error = nullptr);
    QList<Order> merchantOrders(int merchantId, const QString &statusFilter = QString(),
                                QString *error = nullptr);
    QList<Order> allOrders(const QString &statusFilter = QString(), QString *error = nullptr);
    Order orderById(int orderId, QString *error = nullptr);

    bool acceptOrder(int merchantId, int orderId, QString &error);
    bool rejectOrder(int merchantId, int orderId, const QString &reason, QString &error);
    bool finishPreparing(int merchantId, int orderId, QString &error);
    bool requestDelivery(int merchantId, int orderId, QString &error);
    bool confirmReceipt(int customerId, int orderId, QString &error);
    bool cancelOrder(int customerId, int orderId, const QString &reason, QString &error);

    int autoCancelTimeout(QString *error = nullptr);
    int autoComplete(QString *error = nullptr);
    bool cancelPendingForStore(int adminId, int storeId, QString &error);

    QList<OrderItem> itemsForOrder(int orderId, QString *error = nullptr);
    bool restoreStock(int orderId, QString &error);
    bool createRefundRecord(int orderId, double goodsRefund, double deliveryRefund,
                            double platformCost, double riderCompensation,
                            const QString &reason, QString &error);
    bool hasActiveDeliveryTask(int orderId);

private:
    bool merchantOwnsOrder(int merchantId, int orderId);
    bool customerOwnsOrder(int customerId, int orderId);
    QString generateOrderNo();
    Order readOrder(const QSqlQuery &query);
    bool updateStatus(int orderId, OrderStatus from, OrderStatus to, const QString &errorMessage,
                      QString &error);
};
