#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QString>

class CartService {
public:
    bool loadCart(int customerId, int storeId, QList<CartItem> &items, QString &error);
    bool addItem(int customerId, int storeId, int dishId, int quantity, QString &error);
    bool updateQuantity(int customerId, int dishId, int quantity, QString &error);
    bool removeItem(int customerId, int dishId, QString &error);
    bool clear(int customerId, QString &error);
    double total(const QList<CartItem> &items) const;
};
