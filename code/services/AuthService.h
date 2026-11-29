#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QString>

class AuthService {
public:
    bool login(const QString &phone, const QString &password, User &user, QString &error);
    bool registerCustomer(const QString &phone, const QString &password, const QString &name, QString &error);
    bool applyMerchant(const QString &phone, const QString &password, const QString &name,
                       const QString &storeName, const QString &address, const QString &storePhone,
                       double deliveryFee, QString &error);
    bool createRider(int adminId, const QString &phone, const QString &password,
                     const QString &name, QString &error);
    bool createAdmin(int adminId, const QString &phone, const QString &password,
                     const QString &name, QString &error);
    bool setUserStatus(int adminId, int userId, const QString &status, QString &error);
    QList<User> riders(QString *error = nullptr);

    static bool isValidPhone(const QString &phone);
    static bool isValidPassword(const QString &password);

private:
    bool isAdmin(int userId);
};
