#include "../core/DatabaseManager.h"
#include "../services/AuthService.h"
#include "../services/CartService.h"
#include "../services/DeliveryService.h"
#include "../services/LogService.h"
#include "../services/MenuService.h"
#include "../services/OrderService.h"
#include "../services/RefundService.h"
#include "../services/StatsService.h"

#include <QSqlQuery>
#include <QUuid>
#include <QtTest>

class ServiceTest : public QObject {
    Q_OBJECT

private:
    User login(const QString &phone, const QString &password)
    {
        AuthService auth;
        User user;
        QString error;
        const bool ok = auth.login(phone, password, user, error);
        if (!ok) {
            qWarning() << "login failed" << phone << error;
        }
        return user;
    }

    int storeId()
    {
        QSqlQuery query(DatabaseManager::instance().db());
        query.exec(QStringLiteral("SELECT id FROM stores WHERE name='川味小厨'"));
        if (query.next()) {
            return query.value(0).toInt();
        }
        return 0;
    }

    int firstDishId()
    {
        QSqlQuery query(DatabaseManager::instance().db());
        query.exec(QStringLiteral("SELECT id FROM dishes WHERE name='宫保鸡丁'"));
        if (query.next()) {
            return query.value(0).toInt();
        }
        return 0;
    }

    Order placeOrder(int customerId, int storeIdValue, int dishId, int quantity)
    {
        CartService cart;
        QString error;
        if (!cart.addItem(customerId, storeIdValue, dishId, quantity, error)) {
            qWarning() << "addItem failed" << error;
            return Order();
        }
        OrderService orders;
        Order order;
        const QString requestId = QStringLiteral("test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (!orders.placeOrder(customerId, storeIdValue, 1, QStringLiteral("测试订单"),
                               requestId, order, error)) {
            qWarning() << "placeOrder failed" << error;
            return Order();
        }
        return order;
    }

private slots:
    void init()
    {
        DatabaseManager::instance().close();
        QString error;
        QVERIFY2(DatabaseManager::instance().open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(DatabaseManager::instance().initSchema(&error), qPrintable(error));
        QVERIFY2(DatabaseManager::instance().seed(&error), qPrintable(error));
    }

    void cleanupTestCase()
    {
        DatabaseManager::instance().close();
    }

    void loginAndRegistration()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        QCOMPARE(customer.id, 3);
        QVERIFY(customer.role == Role::Customer);

        AuthService auth;
        QString error;
        QVERIFY(!auth.registerCustomer(QStringLiteral("13800000002"), QStringLiteral("abc123"), QStringLiteral("重复"), error));
        QVERIFY2(auth.registerCustomer(QStringLiteral("13900000000"), QStringLiteral("abc123"), QStringLiteral("新顾客"), error),
                 qPrintable(error));
        User newUser = login(QStringLiteral("13900000000"), QStringLiteral("abc123"));
        QVERIFY(newUser.role == Role::Customer);
    }

    void cartAndOrderFlow()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        User rider = login(QStringLiteral("13800000003"), QStringLiteral("rider123"));
        QVERIFY(customer.id > 0 && merchant.id > 0 && rider.id > 0);

        const int sid = storeId();
        const int did = firstDishId();
        QVERIFY(sid > 0 && did > 0);
        CartService cart;
        QString error;
        QVERIFY2(cart.addItem(customer.id, sid, did, 1, error), qPrintable(error));
        QList<CartItem> items;
        QVERIFY2(cart.loadCart(customer.id, sid, items, error), qPrintable(error));
        QCOMPARE(items.size(), 1);
        QCOMPARE(items.first().quantity, 1);

        OrderService orders;
        Order order;
        const QString requestId = QStringLiteral("idem-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
        QVERIFY2(orders.placeOrder(customer.id, sid, 1, QStringLiteral("少辣"), requestId, order, error),
                 qPrintable(error));
        QVERIFY(order.status == OrderStatus::PendingAccept);
        QVERIFY(order.totalAmount > order.itemTotal);

        Order duplicate;
        QVERIFY2(orders.placeOrder(customer.id, sid, 1, QStringLiteral("少辣"), requestId, duplicate, error),
                 qPrintable(error));
        QCOMPARE(duplicate.id, order.id);

        QVERIFY2(orders.acceptOrder(merchant.id, order.id, error), qPrintable(error));
        QVERIFY2(orders.finishPreparing(merchant.id, order.id, error), qPrintable(error));
        QVERIFY2(orders.requestDelivery(merchant.id, order.id, error), qPrintable(error));

        DeliveryService delivery;
        QList<DeliveryTask> tasks = delivery.availableTasks();
        QVERIFY(!tasks.isEmpty());
        int taskId = 0;
        for (const DeliveryTask &task : tasks) {
            if (task.orderId == order.id) {
                taskId = task.id;
            }
        }
        QVERIFY(taskId > 0);
        QVERIFY2(delivery.grabTask(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.pickUp(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.deliver(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(orders.confirmReceipt(customer.id, order.id, error), qPrintable(error));

        Order completed = orders.orderById(order.id);
        QVERIFY(completed.status == OrderStatus::Completed);
    }

    void rejectRestoresStock()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        const int sid = storeId();
        const int did = firstDishId();
        QSqlQuery stockQuery(DatabaseManager::instance().db());
        stockQuery.prepare(QStringLiteral("SELECT stock FROM dishes WHERE id = ?"));
        stockQuery.addBindValue(did);
        QVERIFY(stockQuery.exec() && stockQuery.next());
        const int before = stockQuery.value(0).toInt();
        Order order = placeOrder(customer.id, sid, did, 1);
        QSqlQuery afterQuery(DatabaseManager::instance().db());
        afterQuery.prepare(QStringLiteral("SELECT stock FROM dishes WHERE id = ?"));
        afterQuery.addBindValue(did);
        QVERIFY(afterQuery.exec() && afterQuery.next());
        QCOMPARE(afterQuery.value(0).toInt(), before - 1);
        OrderService orders;
        QString error;
        QVERIFY2(orders.rejectOrder(merchant.id, order.id, QStringLiteral("没食材了"), error), qPrintable(error));
        QSqlQuery restored(DatabaseManager::instance().db());
        restored.prepare(QStringLiteral("SELECT stock FROM dishes WHERE id = ?"));
        restored.addBindValue(did);
        QVERIFY(restored.exec() && restored.next());
        QCOMPARE(restored.value(0).toInt(), before);
        QVERIFY(orders.orderById(order.id).status == OrderStatus::Refunded);
    }

    void refundAfterPickup()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        User rider = login(QStringLiteral("13800000003"), QStringLiteral("rider123"));
        const int sid = storeId();
        const int did = firstDishId();
        Order order = placeOrder(customer.id, sid, did, 1);
        OrderService orders;
        DeliveryService delivery;
        RefundService refunds;
        QString error;
        QVERIFY2(orders.acceptOrder(merchant.id, order.id, error), qPrintable(error));
        QVERIFY2(orders.finishPreparing(merchant.id, order.id, error), qPrintable(error));
        QVERIFY2(orders.requestDelivery(merchant.id, order.id, error), qPrintable(error));
        QList<DeliveryTask> tasks = delivery.availableTasks();
        int taskId = 0;
        for (const DeliveryTask &task : tasks) {
            if (task.orderId == order.id) {
                taskId = task.id;
            }
        }
        QVERIFY(taskId > 0);
        QVERIFY2(delivery.grabTask(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.pickUp(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(refunds.applyRefund(customer.id, order.id, QStringLiteral("不想要了"), error), qPrintable(error));
        QList<RefundRequest> requests = refunds.allRefunds();
        int requestId = 0;
        for (const RefundRequest &request : requests) {
            if (request.orderId == order.id) {
                requestId = request.id;
                QCOMPARE(request.deliveryRefund, 0.0);
                QVERIFY(request.riderCompensation > 0);
            }
        }
        QVERIFY(requestId > 0);
        QVERIFY2(refunds.reviewRefund(1, Role::Admin, requestId, true, QStringLiteral("同意"), error),
                 qPrintable(error));
        QVERIFY(orders.orderById(order.id).status == OrderStatus::Refunded);
    }

    void timeoutAndFailure()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        User rider = login(QStringLiteral("13800000003"), QStringLiteral("rider123"));
        const int sid = storeId();
        const int did = firstDishId();
        Order order = placeOrder(customer.id, sid, did, 1);
        OrderService orders;
        QString error;
        QSqlQuery update(DatabaseManager::instance().db());
        update.prepare(QStringLiteral("UPDATE orders SET created_at = datetime('now','localtime','-20 minutes') WHERE id = ?"));
        update.addBindValue(order.id);
        QVERIFY(update.exec());
        QCOMPARE(orders.autoCancelTimeout(), 1);
        QVERIFY(orders.orderById(order.id).status == OrderStatus::Refunded);

        Order second = placeOrder(customer.id, sid, did, 1);
        DeliveryService delivery;
        QVERIFY2(orders.acceptOrder(merchant.id, second.id, error), qPrintable(error));
        QVERIFY2(orders.finishPreparing(merchant.id, second.id, error), qPrintable(error));
        QVERIFY2(orders.requestDelivery(merchant.id, second.id, error), qPrintable(error));
        QList<DeliveryTask> tasks = delivery.availableTasks();
        int taskId = 0;
        for (const DeliveryTask &task : tasks) {
            if (task.orderId == second.id) {
                taskId = task.id;
            }
        }
        QVERIFY(taskId > 0);
        QVERIFY2(delivery.grabTask(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.reportFailure(rider.id, taskId, QStringLiteral("地址找不到"), error), qPrintable(error));
        QVERIFY(orders.orderById(second.id).status == OrderStatus::PendingDelivery);
        QVERIFY2(delivery.grabTask(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.reportFailure(rider.id, taskId, QStringLiteral("顾客不接电话"), error), qPrintable(error));
        QVERIFY2(delivery.grabTask(rider.id, taskId, error), qPrintable(error));
        QVERIFY2(delivery.reportFailure(rider.id, taskId, QStringLiteral("仍然无法送达"), error), qPrintable(error));
        QVERIFY(orders.orderById(second.id).status == OrderStatus::Refunded);
    }

    void cannotAcceptTwice()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        Order order = placeOrder(customer.id, storeId(), firstDishId(), 1);
        QString error;
        OrderService orders;
        QVERIFY2(orders.acceptOrder(merchant.id, order.id, error), qPrintable(error));
        QVERIFY(!orders.acceptOrder(merchant.id, order.id, error));
    }

    void cannotCancelAfterAccept()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User merchant = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        Order order = placeOrder(customer.id, storeId(), firstDishId(), 1);
        QString error;
        OrderService orders;
        QVERIFY2(orders.acceptOrder(merchant.id, order.id, error), qPrintable(error));
        QVERIFY(!orders.cancelOrder(customer.id, order.id, QStringLiteral("测试取消"), error));
    }

    void cannotConfirmBeforeDelivered()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        Order order = placeOrder(customer.id, storeId(), firstDishId(), 1);
        QString error;
        OrderService orders;
        QVERIFY(!orders.confirmReceipt(customer.id, order.id, error));
    }

    void wrongMerchantCannotAccept()
    {
        User customer = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        User otherMerchant = login(QStringLiteral("13800000004"), QStringLiteral("merchant123"));
        Order order = placeOrder(customer.id, storeId(), firstDishId(), 1);
        QString error;
        OrderService orders;
        QVERIFY(!orders.acceptOrder(otherMerchant.id, order.id, error));
    }

    void statsAndLogs()
    {
        StatsService stats;
        PlatformStats platform = stats.platformDaily();
        QVERIFY(platform.orderCount > 0);
        QList<OperationLog> logs = LogService::logs(20);
        QVERIFY(logs.size() >= 2);
    }
};

QTEST_GUILESS_MAIN(ServiceTest)
#include "test_services.moc"
