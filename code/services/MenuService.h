#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QString>

class MenuService {
public:
    QList<Category> categories(int storeId, QString *error = nullptr);
    QList<Dish> dishes(int storeId, bool onlyOnShelf = false, QString *error = nullptr);
    bool addCategory(int merchantId, int storeId, const QString &name, QString &error);
    bool addDish(int merchantId, int storeId, const Dish &dish, QString &error);
    bool updateDish(int merchantId, const Dish &dish, QString &error);
    bool changeStock(int merchantId, int dishId, int stock, QString &error);
    bool changeStatus(int merchantId, int dishId, DishStatus status, QString &error);
    bool decreaseStock(int dishId, int quantity, QString &error);
    bool increaseStock(int dishId, int quantity, QString &error);
    QList<Dish> topDishes(int storeId, int limit, QString *error = nullptr);

private:
    bool merchantOwnsStore(int merchantId, int storeId);
    bool merchantOwnsDish(int merchantId, int dishId);
};
