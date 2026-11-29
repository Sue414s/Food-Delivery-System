#include "CartService.h"
#include "../core/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool CartService::loadCart(int customerId, int storeId, QList<CartItem> &items, QString &error)
{
    items.clear();
    QSqlQuery cartQuery(DatabaseManager::instance().db());
    cartQuery.prepare(QStringLiteral("SELECT id, store_id FROM carts WHERE customer_id = ?"));
    cartQuery.addBindValue(customerId);
    if (!cartQuery.exec()) {
        error = cartQuery.lastError().text();
        return false;
    }
    if (!cartQuery.next()) {
        return true;
    }
    if (cartQuery.value(1).toInt() != storeId) {
        error = QStringLiteral("购物车只能放一家店铺的菜品，请先清空购物车");
        return false;
    }
    const int cartId = cartQuery.value(0).toInt();
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT ci.dish_id, ci.quantity, d.name, d.price, d.stock, d.status "
        "FROM cart_items ci JOIN dishes d ON d.id = ci.dish_id WHERE ci.cart_id = ? ORDER BY ci.id"));
    query.addBindValue(cartId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    while (query.next()) {
        CartItem item;
        item.dishId = query.value(0).toInt();
        item.quantity = query.value(1).toInt();
        item.dishName = query.value(2).toString();
        item.price = query.value(3).toDouble();
        item.stock = query.value(4).toInt();
        item.status = dishStatusFromString(query.value(5).toString());
        item.subtotal = item.price * item.quantity;
        items.append(item);
    }
    return true;
}

bool CartService::addItem(int customerId, int storeId, int dishId, int quantity, QString &error)
{
    if (quantity <= 0) {
        error = QStringLiteral("数量必须大于 0");
        return false;
    }
    QSqlQuery dishQuery(DatabaseManager::instance().db());
    dishQuery.prepare(QStringLiteral("SELECT store_id, name, price, stock, status FROM dishes WHERE id = ?"));
    dishQuery.addBindValue(dishId);
    if (!dishQuery.exec() || !dishQuery.next()) {
        error = QStringLiteral("菜品不存在");
        return false;
    }
    if (dishQuery.value(0).toInt() != storeId) {
        error = QStringLiteral("菜品不属于当前店铺");
        return false;
    }
    if (dishQuery.value(4).toString() != QStringLiteral("ON_SHELF")) {
        error = QStringLiteral("菜品已下架");
        return false;
    }
    const int stock = dishQuery.value(3).toInt();
    if (stock < quantity) {
        error = QStringLiteral("库存不足，当前仅剩 %1 份").arg(stock);
        return false;
    }

    auto &db = DatabaseManager::instance();
    if (!db.db().transaction()) {
        error = db.db().lastError().text();
        return false;
    }
    QSqlQuery cartQuery(db.db());
    cartQuery.prepare(QStringLiteral("SELECT id, store_id FROM carts WHERE customer_id = ?"));
    cartQuery.addBindValue(customerId);
    if (!cartQuery.exec()) {
        error = cartQuery.lastError().text();
        db.db().rollback();
        return false;
    }
    int cartId = 0;
    if (cartQuery.next()) {
        cartId = cartQuery.value(0).toInt();
        if (cartQuery.value(1).toInt() != storeId) {
            error = QStringLiteral("购物车只能放一家店铺的菜品，请先清空购物车");
            db.db().rollback();
            return false;
        }
    } else {
        QSqlQuery insertCart(db.db());
        insertCart.prepare(QStringLiteral("INSERT INTO carts(customer_id, store_id, updated_at) VALUES(?, ?, ?)"));
        insertCart.addBindValue(customerId);
        insertCart.addBindValue(storeId);
        insertCart.addBindValue(DatabaseManager::nowText());
        if (!insertCart.exec()) {
            error = insertCart.lastError().text();
            db.db().rollback();
            return false;
        }
        cartId = db.lastInsertId();
    }

    QSqlQuery existing(db.db());
    existing.prepare(QStringLiteral("SELECT quantity FROM cart_items WHERE cart_id = ? AND dish_id = ?"));
    existing.addBindValue(cartId);
    existing.addBindValue(dishId);
    int newQuantity = quantity;
    if (existing.exec() && existing.next()) {
        newQuantity += existing.value(0).toInt();
    }
    if (newQuantity > stock) {
        error = QStringLiteral("库存不足，当前仅剩 %1 份").arg(stock);
        db.db().rollback();
        return false;
    }
    QSqlQuery upsert(db.db());
    upsert.prepare(QStringLiteral(
        "INSERT INTO cart_items(cart_id, dish_id, quantity) VALUES(?, ?, ?) "
        "ON CONFLICT(cart_id, dish_id) DO UPDATE SET quantity = excluded.quantity"));
    upsert.addBindValue(cartId);
    upsert.addBindValue(dishId);
    upsert.addBindValue(newQuantity);
    if (!upsert.exec()) {
        error = upsert.lastError().text();
        db.db().rollback();
        return false;
    }
    QSqlQuery touch(db.db());
    touch.prepare(QStringLiteral("UPDATE carts SET updated_at = ? WHERE id = ?"));
    touch.addBindValue(DatabaseManager::nowText());
    touch.addBindValue(cartId);
    touch.exec();
    if (!db.db().commit()) {
        error = db.db().lastError().text();
        return false;
    }
    return true;
}

bool CartService::updateQuantity(int customerId, int dishId, int quantity, QString &error)
{
    QSqlQuery cartQuery(DatabaseManager::instance().db());
    cartQuery.prepare(QStringLiteral("SELECT id FROM carts WHERE customer_id = ?"));
    cartQuery.addBindValue(customerId);
    if (!cartQuery.exec() || !cartQuery.next()) {
        error = QStringLiteral("购物车为空");
        return false;
    }
    const int cartId = cartQuery.value(0).toInt();
    if (quantity <= 0) {
        QSqlQuery remove(DatabaseManager::instance().db());
        remove.prepare(QStringLiteral("DELETE FROM cart_items WHERE cart_id = ? AND dish_id = ?"));
        remove.addBindValue(cartId);
        remove.addBindValue(dishId);
        if (!remove.exec()) {
            error = remove.lastError().text();
            return false;
        }
        return true;
    }
    QSqlQuery stockQuery(DatabaseManager::instance().db());
    stockQuery.prepare(QStringLiteral("SELECT stock, status FROM dishes WHERE id = ?"));
    stockQuery.addBindValue(dishId);
    if (!stockQuery.exec() || !stockQuery.next()) {
        error = QStringLiteral("菜品不存在");
        return false;
    }
    if (stockQuery.value(1).toString() != QStringLiteral("ON_SHELF")) {
        error = QStringLiteral("菜品已下架");
        return false;
    }
    if (stockQuery.value(0).toInt() < quantity) {
        error = QStringLiteral("库存不足");
        return false;
    }
    QSqlQuery update(DatabaseManager::instance().db());
    update.prepare(QStringLiteral("UPDATE cart_items SET quantity = ? WHERE cart_id = ? AND dish_id = ?"));
    update.addBindValue(quantity);
    update.addBindValue(cartId);
    update.addBindValue(dishId);
    if (!update.exec()) {
        error = update.lastError().text();
        return false;
    }
    return true;
}

bool CartService::removeItem(int customerId, int dishId, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "DELETE FROM cart_items WHERE dish_id = ? AND cart_id = (SELECT id FROM carts WHERE customer_id = ?)"));
    query.addBindValue(dishId);
    query.addBindValue(customerId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    return true;
}

bool CartService::clear(int customerId, QString &error)
{
    auto &db = DatabaseManager::instance();
    if (!db.db().transaction()) {
        error = db.db().lastError().text();
        return false;
    }
    QSqlQuery items(db.db());
    items.prepare(QStringLiteral("DELETE FROM cart_items WHERE cart_id = (SELECT id FROM carts WHERE customer_id = ?)"));
    items.addBindValue(customerId);
    if (!items.exec()) {
        error = items.lastError().text();
        db.db().rollback();
        return false;
    }
    QSqlQuery cart(db.db());
    cart.prepare(QStringLiteral("DELETE FROM carts WHERE customer_id = ?"));
    cart.addBindValue(customerId);
    if (!cart.exec()) {
        error = cart.lastError().text();
        db.db().rollback();
        return false;
    }
    if (!db.db().commit()) {
        error = db.db().lastError().text();
        return false;
    }
    return true;
}

double CartService::total(const QList<CartItem> &items) const
{
    double value = 0.0;
    for (const CartItem &item : items) {
        value += item.price * item.quantity;
    }
    return value;
}
