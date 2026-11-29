#include "DatabaseManager.h"
#include "Entities.h"
#include "Security.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
constexpr auto kConnectionName = "food_delivery_connection";

QString formatDateTime(const QDateTime &value)
{
    return value.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

bool DatabaseManager::open(const QString &path, QString *error)
{
    if (m_db.isOpen()) {
        close();
    }
    if (path != QStringLiteral(":memory:")) {
        const QFileInfo info(path);
        QDir().mkpath(info.absolutePath());
    }
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QString::fromLatin1(kConnectionName));
    m_db.setDatabaseName(path);
    if (!m_db.open()) {
        if (error) {
            *error = m_db.lastError().text();
        }
        return false;
    }
    m_path = path;
    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    return true;
}

void DatabaseManager::close()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(QString::fromLatin1(kConnectionName))) {
        QSqlDatabase::removeDatabase(QString::fromLatin1(kConnectionName));
    }
    m_path.clear();
}

bool DatabaseManager::isOpen() const
{
    return m_db.isOpen();
}

QSqlDatabase DatabaseManager::db() const
{
    return m_db;
}

QString DatabaseManager::path() const
{
    return m_path;
}

QString DatabaseManager::nowText()
{
    return formatDateTime(QDateTime::currentDateTime());
}

QString DatabaseManager::dateText(const QDateTime &dateTime)
{
    return formatDateTime(dateTime);
}

bool DatabaseManager::exec(const QString &sql, QString *error)
{
    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        if (error) {
            *error = query.lastError().text() + QStringLiteral("\nSQL: ") + sql;
        }
        return false;
    }
    return true;
}

bool DatabaseManager::initSchema(QString *error)
{
    const QStringList statements = {
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                phone TEXT NOT NULL UNIQUE,
                name TEXT NOT NULL,
                password_salt TEXT NOT NULL,
                password_hash TEXT NOT NULL,
                role TEXT NOT NULL,
                status TEXT NOT NULL DEFAULT 'ACTIVE',
                created_at TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS addresses (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                customer_id INTEGER NOT NULL,
                contact TEXT NOT NULL,
                phone TEXT NOT NULL,
                detail TEXT NOT NULL,
                FOREIGN KEY(customer_id) REFERENCES users(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS stores (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                merchant_id INTEGER NOT NULL UNIQUE,
                name TEXT NOT NULL,
                address TEXT NOT NULL,
                phone TEXT NOT NULL,
                announcement TEXT NOT NULL DEFAULT '',
                delivery_fee REAL NOT NULL DEFAULT 0,
                status TEXT NOT NULL DEFAULT 'PENDING',
                business_hours TEXT NOT NULL DEFAULT '09:00-21:00',
                FOREIGN KEY(merchant_id) REFERENCES users(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS categories (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                store_id INTEGER NOT NULL,
                name TEXT NOT NULL,
                sort_no INTEGER NOT NULL DEFAULT 0,
                FOREIGN KEY(store_id) REFERENCES stores(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS dishes (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                store_id INTEGER NOT NULL,
                category_id INTEGER NOT NULL,
                name TEXT NOT NULL,
                description TEXT NOT NULL DEFAULT '',
                price REAL NOT NULL,
                stock INTEGER NOT NULL DEFAULT 0,
                status TEXT NOT NULL DEFAULT 'ON_SHELF',
                sales_count INTEGER NOT NULL DEFAULT 0,
                FOREIGN KEY(store_id) REFERENCES stores(id),
                FOREIGN KEY(category_id) REFERENCES categories(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS carts (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                customer_id INTEGER NOT NULL UNIQUE,
                store_id INTEGER NOT NULL,
                updated_at TEXT NOT NULL,
                FOREIGN KEY(customer_id) REFERENCES users(id),
                FOREIGN KEY(store_id) REFERENCES stores(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS cart_items (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                cart_id INTEGER NOT NULL,
                dish_id INTEGER NOT NULL,
                quantity INTEGER NOT NULL,
                UNIQUE(cart_id, dish_id),
                FOREIGN KEY(cart_id) REFERENCES carts(id),
                FOREIGN KEY(dish_id) REFERENCES dishes(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS orders (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_no TEXT NOT NULL UNIQUE,
                customer_id INTEGER NOT NULL,
                store_id INTEGER NOT NULL,
                address_snapshot TEXT NOT NULL,
                remark TEXT NOT NULL DEFAULT '',
                item_total REAL NOT NULL,
                delivery_fee REAL NOT NULL,
                total_amount REAL NOT NULL,
                status TEXT NOT NULL DEFAULT 'PENDING_ACCEPT',
                request_id TEXT NOT NULL UNIQUE,
                created_at TEXT NOT NULL,
                accepted_at TEXT NOT NULL DEFAULT '',
                completed_at TEXT NOT NULL DEFAULT '',
                FOREIGN KEY(customer_id) REFERENCES users(id),
                FOREIGN KEY(store_id) REFERENCES stores(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS order_items (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_id INTEGER NOT NULL,
                dish_id INTEGER NOT NULL,
                dish_name TEXT NOT NULL,
                unit_price REAL NOT NULL,
                quantity INTEGER NOT NULL,
                subtotal REAL NOT NULL,
                FOREIGN KEY(order_id) REFERENCES orders(id),
                FOREIGN KEY(dish_id) REFERENCES dishes(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS delivery_tasks (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_id INTEGER NOT NULL UNIQUE,
                rider_id INTEGER,
                status TEXT NOT NULL DEFAULT 'WAITING',
                failure_count INTEGER NOT NULL DEFAULT 0,
                assigned_at TEXT NOT NULL DEFAULT '',
                picked_at TEXT NOT NULL DEFAULT '',
                delivered_at TEXT NOT NULL DEFAULT '',
                FOREIGN KEY(order_id) REFERENCES orders(id),
                FOREIGN KEY(rider_id) REFERENCES users(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS refund_requests (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_id INTEGER NOT NULL,
                customer_id INTEGER NOT NULL,
                reason TEXT NOT NULL,
                status TEXT NOT NULL DEFAULT 'PENDING',
                goods_refund REAL NOT NULL DEFAULT 0,
                delivery_refund REAL NOT NULL DEFAULT 0,
                platform_cost REAL NOT NULL DEFAULT 0,
                rider_compensation REAL NOT NULL DEFAULT 0,
                created_at TEXT NOT NULL,
                reviewed_at TEXT NOT NULL DEFAULT '',
                FOREIGN KEY(order_id) REFERENCES orders(id),
                FOREIGN KEY(customer_id) REFERENCES users(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS refund_records (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                order_id INTEGER NOT NULL UNIQUE,
                goods_refund REAL NOT NULL,
                delivery_refund REAL NOT NULL,
                platform_cost REAL NOT NULL DEFAULT 0,
                rider_compensation REAL NOT NULL DEFAULT 0,
                reason TEXT NOT NULL,
                created_at TEXT NOT NULL,
                FOREIGN KEY(order_id) REFERENCES orders(id)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS operation_logs (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                operator_id INTEGER NOT NULL,
                operator_role TEXT NOT NULL,
                action TEXT NOT NULL,
                object_type TEXT NOT NULL,
                object_id INTEGER NOT NULL,
                before_value TEXT NOT NULL DEFAULT '',
                after_value TEXT NOT NULL DEFAULT '',
                reason TEXT NOT NULL DEFAULT '',
                created_at TEXT NOT NULL
            )
        )"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_orders_customer ON orders(customer_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_orders_store ON orders(store_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_orders_status ON orders(status)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_delivery_status ON delivery_tasks(status)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_refund_status ON refund_requests(status)")
    };

    for (const QString &sql : statements) {
        if (!exec(sql, error)) {
            return false;
        }
    }
    return true;
}

int DatabaseManager::lastInsertId() const
{
    QSqlQuery query(m_db);
    if (query.exec(QStringLiteral("SELECT last_insert_rowid()")) && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::seed(QString *error)
{
    QSqlQuery countQuery(m_db);
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM users")) || !countQuery.next()) {
        if (error) {
            *error = countQuery.lastError().text();
        }
        return false;
    }
    if (countQuery.value(0).toInt() > 0) {
        return true;
    }

    if (!m_db.transaction()) {
        if (error) {
            *error = m_db.lastError().text();
        }
        return false;
    }

    auto insertUser = [&](const QString &phone, const QString &name, const QString &password, Role role) -> int {
        const QString salt = Security::makeSalt();
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO users(phone, name, password_salt, password_hash, role, status, created_at) "
            "VALUES(?, ?, ?, ?, ?, 'ACTIVE', ?)"));
        query.addBindValue(phone);
        query.addBindValue(name);
        query.addBindValue(salt);
        query.addBindValue(Security::hashPassword(password, salt));
        query.addBindValue(roleToString(role));
        query.addBindValue(nowText());
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return 0;
        }
        return lastInsertId();
    };

    const int adminId = insertUser(QStringLiteral("13800000000"), QStringLiteral("平台管理员"),
                                   QStringLiteral("admin123"), Role::Admin);
    const int merchantId = insertUser(QStringLiteral("13800000001"), QStringLiteral("川味小厨"),
                                      QStringLiteral("merchant123"), Role::Merchant);
    const int customerId = insertUser(QStringLiteral("13800000002"), QStringLiteral("苏敬烨"),
                                      QStringLiteral("customer123"), Role::Customer);
    const int riderId = insertUser(QStringLiteral("13800000003"), QStringLiteral("骑手小李"),
                                   QStringLiteral("rider123"), Role::Rider);
    const int pendingMerchantId = insertUser(QStringLiteral("13800000004"), QStringLiteral("茶百味"),
                                             QStringLiteral("merchant123"), Role::Merchant);
    if (adminId == 0 || merchantId == 0 || customerId == 0 || riderId == 0 || pendingMerchantId == 0) {
        m_db.rollback();
        return false;
    }

    auto insertAddress = [&](int userId, const QString &contact, const QString &phone, const QString &detail) {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral("INSERT INTO addresses(customer_id, contact, phone, detail) VALUES(?, ?, ?, ?)"));
        query.addBindValue(userId);
        query.addBindValue(contact);
        query.addBindValue(phone);
        query.addBindValue(detail);
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return false;
        }
        return true;
    };
    if (!insertAddress(customerId, QStringLiteral("苏敬烨"), QStringLiteral("138****8000"),
                       QStringLiteral("XX 大学 1 号楼 302 室"))) {
        m_db.rollback();
        return false;
    }

    auto insertStore = [&](int ownerId, const QString &name, const QString &address, const QString &phone,
                           const QString &announcement, double deliveryFee, StoreStatus status,
                           const QString &hours) -> int {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO stores(merchant_id, name, address, phone, announcement, delivery_fee, status, business_hours) "
            "VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
        query.addBindValue(ownerId);
        query.addBindValue(name);
        query.addBindValue(address);
        query.addBindValue(phone);
        query.addBindValue(announcement);
        query.addBindValue(deliveryFee);
        query.addBindValue(storeStatusToString(status));
        query.addBindValue(hours);
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return 0;
        }
        return lastInsertId();
    };

    const int storeId = insertStore(merchantId, QStringLiteral("川味小厨"), QStringLiteral("XX 大学东门 1 号"),
                                    QStringLiteral("138****8001"), QStringLiteral("本店满 30 减 5，欢迎下单。"),
                                    2.0, StoreStatus::Open, QStringLiteral("09:00-21:00"));
    const int pendingStoreId = insertStore(pendingMerchantId, QStringLiteral("茶百味"), QStringLiteral("XX 大学东门 3 号"),
                                           QStringLiteral("139****2210"), QStringLiteral("新店开业，第二杯半价。"),
                                           1.5, StoreStatus::Pending, QStringLiteral("10:00-22:00"));
    if (storeId == 0 || pendingStoreId == 0) {
        m_db.rollback();
        return false;
    }

    auto insertCategory = [&](int ownerStoreId, const QString &name, int sortNo) -> int {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral("INSERT INTO categories(store_id, name, sort_no) VALUES(?, ?, ?)"));
        query.addBindValue(ownerStoreId);
        query.addBindValue(name);
        query.addBindValue(sortNo);
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return 0;
        }
        return lastInsertId();
    };

    const int hotCategory = insertCategory(storeId, QStringLiteral("热销"), 1);
    const int stapleCategory = insertCategory(storeId, QStringLiteral("主食"), 2);
    const int stirFryCategory = insertCategory(storeId, QStringLiteral("小炒"), 3);
    const int drinkCategory = insertCategory(storeId, QStringLiteral("饮品"), 4);
    if (hotCategory == 0 || stapleCategory == 0 || stirFryCategory == 0 || drinkCategory == 0) {
        m_db.rollback();
        return false;
    }

    auto insertDish = [&](int ownerStoreId, int categoryId, const QString &name, const QString &description,
                          double price, int stock, DishStatus status) -> int {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO dishes(store_id, category_id, name, description, price, stock, status, sales_count) "
            "VALUES(?, ?, ?, ?, ?, ?, ?, 0)"));
        query.addBindValue(ownerStoreId);
        query.addBindValue(categoryId);
        query.addBindValue(name);
        query.addBindValue(description);
        query.addBindValue(price);
        query.addBindValue(stock);
        query.addBindValue(dishStatusToString(status));
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return 0;
        }
        return lastInsertId();
    };

    const int kungPaoId = insertDish(storeId, hotCategory, QStringLiteral("宫保鸡丁"),
                                     QStringLiteral("鸡腿肉、花生、干辣椒，微辣下饭"), 22.0, 50, DishStatus::OnShelf);
    const int fishId = insertDish(storeId, stirFryCategory, QStringLiteral("鱼香肉丝"),
                                  QStringLiteral("里脊肉、木耳、胡萝卜，酸甜微辣"), 20.0, 30, DishStatus::OnShelf);
    const int tofuId = insertDish(storeId, stirFryCategory, QStringLiteral("麻婆豆腐"),
                                  QStringLiteral("嫩豆腐、牛肉末、花椒，麻辣鲜香"), 16.0, 0, DishStatus::OnShelf);
    const int riceId = insertDish(storeId, stapleCategory, QStringLiteral("米饭"),
                                  QStringLiteral("东北大米，软糯香甜"), 2.0, 100, DishStatus::OnShelf);
    const int drinkId = insertDish(storeId, drinkCategory, QStringLiteral("酸梅汤"),
                                   QStringLiteral("冰镇酸梅汤"), 6.0, 20, DishStatus::OnShelf);
    if (kungPaoId == 0 || fishId == 0 || tofuId == 0 || riceId == 0 || drinkId == 0) {
        m_db.rollback();
        return false;
    }

    auto insertOrder = [&](const QString &orderNo, int customer, int store, const QString &address,
                           const QString &remark, double itemTotal, double deliveryFee, OrderStatus status,
                           const QString &requestId, const QDateTime &createdAt) -> int {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO orders(order_no, customer_id, store_id, address_snapshot, remark, item_total, "
            "delivery_fee, total_amount, status, request_id, created_at) "
            "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
        query.addBindValue(orderNo);
        query.addBindValue(customer);
        query.addBindValue(store);
        query.addBindValue(address);
        query.addBindValue(remark.isNull() ? QStringLiteral("") : remark);
        query.addBindValue(itemTotal);
        query.addBindValue(deliveryFee);
        query.addBindValue(itemTotal + deliveryFee);
        query.addBindValue(orderStatusToString(status));
        query.addBindValue(requestId);
        query.addBindValue(formatDateTime(createdAt));
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return 0;
        }
        return lastInsertId();
    };

    auto insertOrderItem = [&](int orderId, int dishId, const QString &name, double price, int quantity) {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO order_items(order_id, dish_id, dish_name, unit_price, quantity, subtotal) "
            "VALUES(?, ?, ?, ?, ?, ?)"));
        query.addBindValue(orderId);
        query.addBindValue(dishId);
        query.addBindValue(name);
        query.addBindValue(price);
        query.addBindValue(quantity);
        query.addBindValue(price * quantity);
        if (!query.exec()) {
            if (error) {
                *error = query.lastError().text();
            }
            return false;
        }
        return true;
    };

    const QDateTime now = QDateTime::currentDateTime();
    const QString address = QStringLiteral("苏敬烨 138****8000 / XX 大学 1 号楼 302 室");

    const int pendingOrderId = insertOrder(QStringLiteral("ORD202610310001"), customerId, storeId, address,
                                           QStringLiteral("少辣"), 22.0, 2.0, OrderStatus::PendingAccept,
                                           QStringLiteral("seed-order-1"), now.addSecs(-120));
    if (pendingOrderId == 0 || !insertOrderItem(pendingOrderId, kungPaoId, QStringLiteral("宫保鸡丁"), 22.0, 1)) {
        m_db.rollback();
        return false;
    }

    const int deliveryOrderId = insertOrder(QStringLiteral("ORD202610310002"), customerId, storeId, address,
                                            QStringLiteral("不要香菜"), 22.0, 2.0, OrderStatus::PendingDelivery,
                                            QStringLiteral("seed-order-2"), now.addSecs(-600));
    if (deliveryOrderId == 0 || !insertOrderItem(deliveryOrderId, fishId, QStringLiteral("鱼香肉丝"), 20.0, 1)
        || !insertOrderItem(deliveryOrderId, riceId, QStringLiteral("米饭"), 2.0, 1)) {
        m_db.rollback();
        return false;
    }
    QSqlQuery taskQuery(m_db);
    taskQuery.prepare(QStringLiteral(
        "INSERT INTO delivery_tasks(order_id, rider_id, status, failure_count) VALUES(?, NULL, 'WAITING', 0)"));
    taskQuery.addBindValue(deliveryOrderId);
    if (!taskQuery.exec()) {
        m_db.rollback();
        return false;
    }

    const int completedOrderId = insertOrder(QStringLiteral("ORD202610310003"), customerId, storeId, address,
                                             QString(), 24.0, 2.0, OrderStatus::Completed,
                                             QStringLiteral("seed-order-3"), now.addDays(-1));
    if (completedOrderId == 0 || !insertOrderItem(completedOrderId, kungPaoId, QStringLiteral("宫保鸡丁"), 22.0, 1)
        || !insertOrderItem(completedOrderId, riceId, QStringLiteral("米饭"), 2.0, 1)) {
        m_db.rollback();
        return false;
    }
    QSqlQuery completedTask(m_db);
    completedTask.prepare(QStringLiteral(
        "INSERT INTO delivery_tasks(order_id, rider_id, status, failure_count, assigned_at, picked_at, delivered_at) "
        "VALUES(?, ?, 'DELIVERED', 0, ?, ?, ?)"));
    completedTask.addBindValue(completedOrderId);
    completedTask.addBindValue(riderId);
    completedTask.addBindValue(formatDateTime(now.addDays(-1).addSecs(-1800)));
    completedTask.addBindValue(formatDateTime(now.addDays(-1).addSecs(-1500)));
    completedTask.addBindValue(formatDateTime(now.addDays(-1).addSecs(-600)));
    if (!completedTask.exec()) {
        m_db.rollback();
        return false;
    }
    QSqlQuery updateOrder(m_db);
    updateOrder.prepare(QStringLiteral("UPDATE orders SET accepted_at = ?, completed_at = ? WHERE id = ?"));
    updateOrder.addBindValue(formatDateTime(now.addDays(-1).addSecs(-2100)));
    updateOrder.addBindValue(formatDateTime(now.addDays(-1).addSecs(-600)));
    updateOrder.addBindValue(completedOrderId);
    updateOrder.exec();

    auto insertLog = [&](int operatorId, Role role, const QString &action, const QString &objectType,
                         int objectId, const QString &reason) {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO operation_logs(operator_id, operator_role, action, object_type, object_id, "
            "before_value, after_value, reason, created_at) VALUES(?, ?, ?, ?, ?, '', '', ?, ?)"));
        query.addBindValue(operatorId);
        query.addBindValue(roleToString(role));
        query.addBindValue(action);
        query.addBindValue(objectType);
        query.addBindValue(objectId);
        query.addBindValue(reason);
        query.addBindValue(nowText());
        return query.exec();
    };
    insertLog(adminId, Role::Admin, QStringLiteral("初始化演示数据"), QStringLiteral("SYSTEM"), 0,
              QStringLiteral("创建账号、店铺、菜品和演示订单"));
    insertLog(merchantId, Role::Merchant, QStringLiteral("初始化店铺"), QStringLiteral("STORE"), storeId,
              QStringLiteral("川味小厨开业"));

    if (!m_db.commit()) {
        if (error) {
            *error = m_db.lastError().text();
        }
        return false;
    }
    return true;
}
