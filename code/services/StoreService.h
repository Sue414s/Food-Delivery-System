#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QString>

class StoreService {
public:
    bool merchantStore(int merchantId, Store &store, QString &error);
    bool storeById(int storeId, Store &store, QString &error);
    bool updateStore(int merchantId, const Store &store, QString &error);
    bool setStatus(int merchantId, StoreStatus status, QString &error);
    QList<Store> openStores(QString *error = nullptr);
    QList<Store> pendingStores(QString *error = nullptr);
    QList<Store> allStores(QString *error = nullptr);

    bool approveStore(int adminId, int storeId, QString &error);
    bool rejectStore(int adminId, int storeId, const QString &reason, QString &error);
    bool banStore(int adminId, int storeId, const QString &reason, QString &error);
    bool unbanStore(int adminId, int storeId, QString &error);

private:
    bool isAdmin(int userId);
};
