#include "AuthService.h"
#include "../core/DatabaseManager.h"
#include "../core/Security.h"
#include "LogService.h"

#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool AuthService::isValidPhone(const QString &phone)
{
    static const QRegularExpression regex(QStringLiteral("^1[3-9]\\d{9}$"));
    return regex.match(phone.trimmed()).hasMatch();
}

bool AuthService::isValidPassword(const QString &password)
{
    return password.size() >= 6 && password.size() <= 20;
}

bool AuthService::isAdmin(int userId)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT role, status FROM users WHERE id = ?"));
    query.addBindValue(userId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    return query.value(1).toString() == QStringLiteral("ACTIVE")
        && query.value(0).toString() == QStringLiteral("ADMIN");
}

bool AuthService::login(const QString &phone, const QString &password, User &user, QString &error)
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT * FROM users WHERE phone = ?"));
    query.addBindValue(phone.trimmed());
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        error = QStringLiteral("账号不存在，请先注册");
        return false;
    }
    if (query.value(QStringLiteral("status")).toString() != QStringLiteral("ACTIVE")) {
        error = QStringLiteral("账号已被禁用，请联系管理员");
        return false;
    }
    const QString salt = query.value(QStringLiteral("password_salt")).toString();
    const QString hash = query.value(QStringLiteral("password_hash")).toString();
    if (!Security::verifyPassword(password, salt, hash)) {
        error = QStringLiteral("密码错误");
        return false;
    }
    user.id = query.value(QStringLiteral("id")).toInt();
    user.phone = query.value(QStringLiteral("phone")).toString();
    user.name = query.value(QStringLiteral("name")).toString();
    user.passwordSalt = salt;
    user.passwordHash = hash;
    user.role = roleFromString(query.value(QStringLiteral("role")).toString());
    user.status = query.value(QStringLiteral("status")).toString();
    user.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(),
                                           QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return true;
}

bool AuthService::registerCustomer(const QString &phone, const QString &password,
                                   const QString &name, QString &error)
{
    const QString normalizedPhone = phone.trimmed();
    if (!isValidPhone(normalizedPhone)) {
        error = QStringLiteral("请输入正确的 11 位手机号");
        return false;
    }
    if (!isValidPassword(password)) {
        error = QStringLiteral("密码长度需为 6-20 位");
        return false;
    }
    if (name.trimmed().isEmpty()) {
        error = QStringLiteral("请输入姓名");
        return false;
    }
    QSqlQuery exists(DatabaseManager::instance().db());
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM users WHERE phone = ?"));
    exists.addBindValue(normalizedPhone);
    if (!exists.exec() || !exists.next()) {
        error = exists.lastError().text();
        return false;
    }
    if (exists.value(0).toInt() > 0) {
        error = QStringLiteral("该手机号已注册，请直接登录");
        return false;
    }
    const QString salt = Security::makeSalt();
    QSqlQuery insert(DatabaseManager::instance().db());
    insert.prepare(QStringLiteral(
        "INSERT INTO users(phone, name, password_salt, password_hash, role, status, created_at) "
        "VALUES(?, ?, ?, ?, 'CUSTOMER', 'ACTIVE', ?)"));
    insert.addBindValue(normalizedPhone);
    insert.addBindValue(name.trimmed());
    insert.addBindValue(salt);
    insert.addBindValue(Security::hashPassword(password, salt));
    insert.addBindValue(DatabaseManager::nowText());
    if (!insert.exec()) {
        error = insert.lastError().text();
        return false;
    }
    const int userId = DatabaseManager::instance().lastInsertId();
    LogService::log(userId, Role::Customer, QStringLiteral("顾客注册"), QStringLiteral("USER"),
                    userId, QString(), QStringLiteral("CUSTOMER"), QStringLiteral("手机号注册"));
    return true;
}

bool AuthService::applyMerchant(const QString &phone, const QString &password, const QString &name,
                                const QString &storeName, const QString &address,
                                const QString &storePhone, double deliveryFee, QString &error)
{
    const QString normalizedPhone = phone.trimmed();
    if (!isValidPhone(normalizedPhone)) {
        error = QStringLiteral("请输入正确的 11 位手机号");
        return false;
    }
    if (!isValidPassword(password)) {
        error = QStringLiteral("密码长度需为 6-20 位");
        return false;
    }
    if (name.trimmed().isEmpty() || storeName.trimmed().isEmpty() || address.trimmed().isEmpty()) {
        error = QStringLiteral("姓名、店铺名称和地址不能为空");
        return false;
    }
    if (deliveryFee < 0) {
        error = QStringLiteral("配送费不能为负数");
        return false;
    }
    QSqlQuery exists(DatabaseManager::instance().db());
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM users WHERE phone = ?"));
    exists.addBindValue(normalizedPhone);
    if (!exists.exec() || !exists.next()) {
        error = exists.lastError().text();
        return false;
    }
    if (exists.value(0).toInt() > 0) {
        error = QStringLiteral("该手机号已注册，请直接登录");
        return false;
    }

    auto &db = DatabaseManager::instance();
    if (!db.db().transaction()) {
        error = db.db().lastError().text();
        return false;
    }
    const QString salt = Security::makeSalt();
    QSqlQuery userQuery(db.db());
    userQuery.prepare(QStringLiteral(
        "INSERT INTO users(phone, name, password_salt, password_hash, role, status, created_at) "
        "VALUES(?, ?, ?, ?, 'MERCHANT', 'ACTIVE', ?)"));
    userQuery.addBindValue(normalizedPhone);
    userQuery.addBindValue(name.trimmed());
    userQuery.addBindValue(salt);
    userQuery.addBindValue(Security::hashPassword(password, salt));
    userQuery.addBindValue(DatabaseManager::nowText());
    if (!userQuery.exec()) {
        error = userQuery.lastError().text();
        db.db().rollback();
        return false;
    }
    const int merchantId = db.lastInsertId();

    QSqlQuery storeQuery(db.db());
    storeQuery.prepare(QStringLiteral(
        "INSERT INTO stores(merchant_id, name, address, phone, announcement, delivery_fee, status, business_hours) "
        "VALUES(?, ?, ?, ?, '', ?, 'PENDING', '09:00-21:00')"));
    storeQuery.addBindValue(merchantId);
    storeQuery.addBindValue(storeName.trimmed());
    storeQuery.addBindValue(address.trimmed());
    storeQuery.addBindValue(storePhone.trimmed());
    storeQuery.addBindValue(deliveryFee);
    if (!storeQuery.exec()) {
        error = storeQuery.lastError().text();
        db.db().rollback();
        return false;
    }
    const int storeId = db.lastInsertId();
    if (!db.db().commit()) {
        error = db.db().lastError().text();
        return false;
    }
    LogService::log(merchantId, Role::Merchant, QStringLiteral("提交入驻申请"), QStringLiteral("STORE"),
                    storeId, QString(), QStringLiteral("PENDING"), QStringLiteral("等待管理员审核"));
    return true;
}

bool AuthService::createRider(int adminId, const QString &phone, const QString &password,
                              const QString &name, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以创建骑手账号");
        return false;
    }
    const QString normalizedPhone = phone.trimmed();
    if (!isValidPhone(normalizedPhone) || !isValidPassword(password) || name.trimmed().isEmpty()) {
        error = QStringLiteral("手机号、密码或姓名不合法");
        return false;
    }
    const QString salt = Security::makeSalt();
    QSqlQuery insert(DatabaseManager::instance().db());
    insert.prepare(QStringLiteral(
        "INSERT INTO users(phone, name, password_salt, password_hash, role, status, created_at) "
        "VALUES(?, ?, ?, ?, 'RIDER', 'ACTIVE', ?)"));
    insert.addBindValue(normalizedPhone);
    insert.addBindValue(name.trimmed());
    insert.addBindValue(salt);
    insert.addBindValue(Security::hashPassword(password, salt));
    insert.addBindValue(DatabaseManager::nowText());
    if (!insert.exec()) {
        error = insert.lastError().text();
        return false;
    }
    const int userId = DatabaseManager::instance().lastInsertId();
    LogService::log(adminId, Role::Admin, QStringLiteral("创建骑手账号"), QStringLiteral("USER"),
                    userId, QString(), QStringLiteral("RIDER"), name);
    return true;
}

bool AuthService::createAdmin(int adminId, const QString &phone, const QString &password,
                              const QString &name, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以创建管理员账号");
        return false;
    }
    const QString normalizedPhone = phone.trimmed();
    if (!isValidPhone(normalizedPhone) || !isValidPassword(password) || name.trimmed().isEmpty()) {
        error = QStringLiteral("手机号、密码或姓名不合法");
        return false;
    }
    const QString salt = Security::makeSalt();
    QSqlQuery insert(DatabaseManager::instance().db());
    insert.prepare(QStringLiteral(
        "INSERT INTO users(phone, name, password_salt, password_hash, role, status, created_at) "
        "VALUES(?, ?, ?, ?, 'ADMIN', 'ACTIVE', ?)"));
    insert.addBindValue(normalizedPhone);
    insert.addBindValue(name.trimmed());
    insert.addBindValue(salt);
    insert.addBindValue(Security::hashPassword(password, salt));
    insert.addBindValue(DatabaseManager::nowText());
    if (!insert.exec()) {
        error = insert.lastError().text();
        return false;
    }
    const int userId = DatabaseManager::instance().lastInsertId();
    LogService::log(adminId, Role::Admin, QStringLiteral("创建管理员账号"), QStringLiteral("USER"),
                    userId, QString(), QStringLiteral("ADMIN"), name);
    return true;
}

bool AuthService::setUserStatus(int adminId, int userId, const QString &status, QString &error)
{
    if (!isAdmin(adminId)) {
        error = QStringLiteral("只有平台管理员可以修改账号状态");
        return false;
    }
    if (status != QStringLiteral("ACTIVE") && status != QStringLiteral("DISABLED")) {
        error = QStringLiteral("账号状态不合法");
        return false;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE users SET status = ? WHERE id = ?"));
    query.addBindValue(status);
    query.addBindValue(userId);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    LogService::log(adminId, Role::Admin, QStringLiteral("修改账号状态"), QStringLiteral("USER"),
                    userId, QString(), status, QStringLiteral("管理员操作"));
    return true;
}

QList<User> AuthService::riders(QString *error)
{
    QList<User> result;
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral(
            "SELECT * FROM users WHERE role = 'RIDER' AND status = 'ACTIVE' ORDER BY id"))) {
        if (error) {
            *error = query.lastError().text();
        }
        return result;
    }
    while (query.next()) {
        User user;
        user.id = query.value(QStringLiteral("id")).toInt();
        user.phone = query.value(QStringLiteral("phone")).toString();
        user.name = query.value(QStringLiteral("name")).toString();
        user.role = Role::Rider;
        user.status = query.value(QStringLiteral("status")).toString();
        result.append(user);
    }
    return result;
}
