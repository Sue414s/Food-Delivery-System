#include "MenuService.h"
#include "../core/DatabaseManager.h"
#include "LogService.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Dish readDish(const QSqlQuery &query)
{
    Dish dish;
    dish.id = query.value(QStringLiteral("id")).toInt();
    dish.storeId = query.value(QStringLiteral("store_id")).toInt();
    dish.categoryId = query.value(QStringLiteral("category_id")).toInt();
    dish.name = query.value(QStringLiteral("name")).toString();
    dish.description = query.value(QStringLiteral("description")).toString();
    dish.price = query.value(QStringLiteral("price")).toDouble();
    dish.stock = query.value(QStringLiteral("stock")).toInt();
    dish.status = dishStatusFromString(query.value(QStringLiteral("status")).toString());
    dish.salesCount = query.value(QStringLiteral("sales_count")).toInt();
    return dish;
}

Category readCategory(const QSqlQuery &query)
{
    Category category;
    category.id = query.value(QStringLiteral("id")).toInt();
    category.storeId = query.value(QStringLiteral("store_id")).toInt();
    category.name = query.value(QStringLiteral("name")).toString();
    category.sortNo = query.value(QStringLiteral("sort_no")).toInt();
    return category;
}
}

bool MenuService::merchantOwnsStore(int merchantId, int storeId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM stores WHERE id = ? AND merchant_id = ?"));
    query.addBindValue(storeId);
    query.addBindValue(merchantId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

bool MenuService::merchantOwnsDish(int merchantId, int dishId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM dishes d JOIN stores s ON s.id = d.store_id "
        "WHERE d.id = ? AND s.merchant_id = ?"));
    query.addBindValue(dishId);
    query.addBindValue(merchantId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

QList<Category> MenuService::categories(int storeId, QString *error)
{
    QList<Category> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT * FROM categories WHERE store_id = ? ORDER BY sort_no, id"));
    query.addBindValue(storeId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readCategory(query));
    }
    return result;
}

QList<Dish> MenuService::dishes(int storeId, bool onlyOnShelf, QString *error)
{
    QList<Dish> result;
    QSqlQuery query(DatabaseManager::instance().db());
    if (onlyOnShelf) {
        query.prepare(QStringLiteral(
            "SELECT * FROM dishes WHERE store_id = ? AND status = 'ON_SHELF' ORDER BY category_id, id"));
    } else {
        query.prepare(QStringLiteral("SELECT * FROM dishes WHERE store_id = ? ORDER BY category_id, id"));
    }
    query.addBindValue(storeId);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        result.append(readDish(query));
    }
    return result;
}

bool MenuService::addCategory(int merchantId, int storeId, const QString &name, QString &error)
{
    if (!merchantOwnsStore(merchantId, storeId)) {
        error = QStringLiteral("只能管理自己的店铺");
        return false;
    }
    if (name.trimmed().isEmpty()) {
        error = QStringLiteral("分类名称不能为空");
        return false;
    }
    QSqlQuery sortQuery(DatabaseManager::instance().db());
    sortQuery.prepare(QStringLiteral("SELECT COALESCE(MAX(sort_no), 0) + 1 FROM categories WHERE store_id = ?"));
    sortQuery.addBindValue(storeId);
    int sortNo = 1;
    if (sortQuery.exec() && sortQuery.next()) {
        sortNo = sortQuery.value(0).toInt();
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("INSERT INTO categories(store_id, name, sort_no) VALUES(?, ?, ?)"));
    query.addBindValue(storeId);
    query.addBindValue(name.trimmed());
    query.addBindValue(sortNo);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("新增菜品分类"), QStringLiteral("CATEGORY"),
                    DatabaseManager::instance().lastInsertId(), QString(), name,
                    QStringLiteral("商家操作"));
    return true;
}

bool MenuService::addDish(int merchantId, int storeId, const Dish &dish, QString &error)
{
    if (!merchantOwnsStore(merchantId, storeId)) {
        error = QStringLiteral("只能管理自己的店铺");
        return false;
    }
    if (dish.name.trimmed().isEmpty()) {
        error = QStringLiteral("菜品名称不能为空");
        return false;
    }
    if (dish.price < 0 || dish.stock < 0) {
        error = QStringLiteral("价格和库存不能为负数");
        return false;
    }
    QSqlQuery categoryQuery(DatabaseManager::instance().db());
    categoryQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM categories WHERE id = ? AND store_id = ?"));
    categoryQuery.addBindValue(dish.categoryId);
    categoryQuery.addBindValue(storeId);
    if (!categoryQuery.exec() || !categoryQuery.next() || categoryQuery.value(0).toInt() == 0) {
        error = QStringLiteral("菜品分类不存在");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO dishes(store_id, category_id, name, description, price, stock, status, sales_count) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, 0)"));
    query.addBindValue(storeId);
    query.addBindValue(dish.categoryId);
    query.addBindValue(dish.name.trimmed());
    query.addBindValue(dish.description);
    query.addBindValue(dish.price);
    query.addBindValue(dish.stock);
    query.addBindValue(dishStatusToString(dish.status));
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("新增菜品"), QStringLiteral("DISH"),
                    DatabaseManager::instance().lastInsertId(), QString(), dish.name,
                    QStringLiteral("商家操作"));
    return true;
}

bool MenuService::updateDish(int merchantId, const Dish &dish, QString &error)
{
    if (!merchantOwnsDish(merchantId, dish.id)) {
        error = QStringLiteral("只能管理自己店铺的菜品");
        return false;
    }
    if (dish.name.trimmed().isEmpty() || dish.price < 0 || dish.stock < 0) {
        error = QStringLiteral("菜品名称、价格或库存不合法");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE dishes SET category_id = ?, name = ?, description = ?, price = ?, stock = ?, status = ? "
        "WHERE id = ?"));
    query.addBindValue(dish.categoryId);
    query.addBindValue(dish.name.trimmed());
    query.addBindValue(dish.description);
    query.addBindValue(dish.price);
    query.addBindValue(dish.stock);
    query.addBindValue(dishStatusToString(dish.status));
    query.addBindValue(dish.id);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("修改菜品"), QStringLiteral("DISH"),
                    dish.id, QString(), dish.name, QStringLiteral("商家操作"));
    return true;
}

bool MenuService::changeStock(int merchantId, int dishId, int stock, QString &error)
{
    if (!merchantOwnsDish(merchantId, dishId)) {
        error = QStringLiteral("只能管理自己店铺的菜品");
        return false;
    }
    if (stock < 0) {
        error = QStringLiteral("库存不能为负数");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE dishes SET stock = ? WHERE id = ?"));
    query.addBindValue(stock);
    query.addBindValue(dishId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("修改库存"), QStringLiteral("DISH"),
                    dishId, QString(), QString::number(stock), QStringLiteral("商家补货"));
    return true;
}

bool MenuService::changeStatus(int merchantId, int dishId, DishStatus status, QString &error)
{
    if (!merchantOwnsDish(merchantId, dishId)) {
        error = QStringLiteral("只能管理自己店铺的菜品");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE dishes SET status = ? WHERE id = ?"));
    query.addBindValue(dishStatusToString(status));
    query.addBindValue(dishId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("修改菜品状态"), QStringLiteral("DISH"),
                    dishId, QString(), dishStatusToString(status), QStringLiteral("商家操作"));
    return true;
}

bool MenuService::decreaseStock(int dishId, int quantity, QString &error)
{
    if (quantity <= 0) {
        error = QStringLiteral("扣减数量必须大于 0");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE dishes SET stock = stock - ? WHERE id = ? AND stock >= ?"));
    query.addBindValue(quantity);
    query.addBindValue(dishId);
    query.addBindValue(quantity);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        error = QStringLiteral("库存不足，菜品可能已售罄");
        return false;
    }
    return true;
}

bool MenuService::increaseStock(int dishId, int quantity, QString &error)
{
    if (quantity <= 0) {
        error = QStringLiteral("回补数量必须大于 0");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE dishes SET stock = stock + ? WHERE id = ?"));
    query.addBindValue(quantity);
    query.addBindValue(dishId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    return true;
}

QList<Dish> MenuService::topDishes(int storeId, int limit, QString *error)
{
    QList<Dish> result;
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT d.*, COALESCE(SUM(CASE WHEN o.status = 'COMPLETED' THEN oi.quantity ELSE 0 END), 0) AS sold "
        "FROM dishes d "
        "LEFT JOIN order_items oi ON oi.dish_id = d.id "
        "LEFT JOIN orders o ON o.id = oi.order_id "
        "WHERE d.store_id = ? GROUP BY d.id ORDER BY sold DESC, d.sales_count DESC LIMIT ?"));
    query.addBindValue(storeId);
    query.addBindValue(limit);
    if (!query.exec()) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        Dish dish = readDish(query);
        dish.salesCount = query.value(QStringLiteral("sold")).toInt();
        result.append(dish);
    }
    return result;
}
