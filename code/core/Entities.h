#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

enum class Role {
    Customer,
    Merchant,
    Rider,
    Admin,
    System
};

enum class StoreStatus {
    Pending,
    Open,
    Resting,
    Banned,
    Rejected
};

enum class DishStatus {
    OnShelf,
    OffShelf
};

enum class OrderStatus {
    PendingAccept,
    Preparing,
    PendingDelivery,
    Delivering,
    Delivered,
    Completed,
    Refunded
};

enum class DeliveryStatus {
    Waiting,
    Assigned,
    PickedUp,
    Delivered,
    Failed
};

enum class RefundStatus {
    Pending,
    Approved,
    Rejected
};

inline QString roleToString(Role role)
{
    switch (role) {
    case Role::Customer: return QStringLiteral("CUSTOMER");
    case Role::Merchant: return QStringLiteral("MERCHANT");
    case Role::Rider: return QStringLiteral("RIDER");
    case Role::Admin: return QStringLiteral("ADMIN");
    case Role::System: return QStringLiteral("SYSTEM");
    }
    return QStringLiteral("CUSTOMER");
}

inline Role roleFromString(const QString &value)
{
    if (value == QStringLiteral("MERCHANT")) return Role::Merchant;
    if (value == QStringLiteral("RIDER")) return Role::Rider;
    if (value == QStringLiteral("ADMIN")) return Role::Admin;
    if (value == QStringLiteral("SYSTEM")) return Role::System;
    return Role::Customer;
}

inline QString roleLabel(Role role)
{
    switch (role) {
    case Role::Customer: return QStringLiteral("顾客");
    case Role::Merchant: return QStringLiteral("商家");
    case Role::Rider: return QStringLiteral("配送人员");
    case Role::Admin: return QStringLiteral("平台管理员");
    case Role::System: return QStringLiteral("系统");
    }
    return QStringLiteral("未知");
}

inline QString storeStatusToString(StoreStatus status)
{
    switch (status) {
    case StoreStatus::Pending: return QStringLiteral("PENDING");
    case StoreStatus::Open: return QStringLiteral("OPEN");
    case StoreStatus::Resting: return QStringLiteral("RESTING");
    case StoreStatus::Banned: return QStringLiteral("BANNED");
    case StoreStatus::Rejected: return QStringLiteral("REJECTED");
    }
    return QStringLiteral("PENDING");
}

inline StoreStatus storeStatusFromString(const QString &value)
{
    if (value == QStringLiteral("OPEN")) return StoreStatus::Open;
    if (value == QStringLiteral("RESTING")) return StoreStatus::Resting;
    if (value == QStringLiteral("BANNED")) return StoreStatus::Banned;
    if (value == QStringLiteral("REJECTED")) return StoreStatus::Rejected;
    return StoreStatus::Pending;
}

inline QString storeStatusLabel(StoreStatus status)
{
    switch (status) {
    case StoreStatus::Pending: return QStringLiteral("待审核");
    case StoreStatus::Open: return QStringLiteral("营业中");
    case StoreStatus::Resting: return QStringLiteral("休息中");
    case StoreStatus::Banned: return QStringLiteral("已封禁");
    case StoreStatus::Rejected: return QStringLiteral("已驳回");
    }
    return QStringLiteral("未知");
}

inline QString dishStatusToString(DishStatus status)
{
    return status == DishStatus::OnShelf ? QStringLiteral("ON_SHELF") : QStringLiteral("OFF_SHELF");
}

inline DishStatus dishStatusFromString(const QString &value)
{
    return value == QStringLiteral("ON_SHELF") ? DishStatus::OnShelf : DishStatus::OffShelf;
}

inline QString dishStatusLabel(DishStatus status)
{
    return status == DishStatus::OnShelf ? QStringLiteral("已上架") : QStringLiteral("已下架");
}

inline QString orderStatusToString(OrderStatus status)
{
    switch (status) {
    case OrderStatus::PendingAccept: return QStringLiteral("PENDING_ACCEPT");
    case OrderStatus::Preparing: return QStringLiteral("PREPARING");
    case OrderStatus::PendingDelivery: return QStringLiteral("PENDING_DELIVERY");
    case OrderStatus::Delivering: return QStringLiteral("DELIVERING");
    case OrderStatus::Delivered: return QStringLiteral("DELIVERED");
    case OrderStatus::Completed: return QStringLiteral("COMPLETED");
    case OrderStatus::Refunded: return QStringLiteral("REFUNDED");
    }
    return QStringLiteral("PENDING_ACCEPT");
}

inline OrderStatus orderStatusFromString(const QString &value)
{
    if (value == QStringLiteral("PREPARING")) return OrderStatus::Preparing;
    if (value == QStringLiteral("PENDING_DELIVERY")) return OrderStatus::PendingDelivery;
    if (value == QStringLiteral("DELIVERING")) return OrderStatus::Delivering;
    if (value == QStringLiteral("DELIVERED")) return OrderStatus::Delivered;
    if (value == QStringLiteral("COMPLETED")) return OrderStatus::Completed;
    if (value == QStringLiteral("REFUNDED")) return OrderStatus::Refunded;
    return OrderStatus::PendingAccept;
}

inline QString orderStatusLabel(OrderStatus status)
{
    switch (status) {
    case OrderStatus::PendingAccept: return QStringLiteral("待接单");
    case OrderStatus::Preparing: return QStringLiteral("制作中");
    case OrderStatus::PendingDelivery: return QStringLiteral("待配送");
    case OrderStatus::Delivering: return QStringLiteral("配送中");
    case OrderStatus::Delivered: return QStringLiteral("已送达");
    case OrderStatus::Completed: return QStringLiteral("已完成");
    case OrderStatus::Refunded: return QStringLiteral("已退款");
    }
    return QStringLiteral("未知");
}

inline QString deliveryStatusToString(DeliveryStatus status)
{
    switch (status) {
    case DeliveryStatus::Waiting: return QStringLiteral("WAITING");
    case DeliveryStatus::Assigned: return QStringLiteral("ASSIGNED");
    case DeliveryStatus::PickedUp: return QStringLiteral("PICKED_UP");
    case DeliveryStatus::Delivered: return QStringLiteral("DELIVERED");
    case DeliveryStatus::Failed: return QStringLiteral("FAILED");
    }
    return QStringLiteral("WAITING");
}

inline DeliveryStatus deliveryStatusFromString(const QString &value)
{
    if (value == QStringLiteral("ASSIGNED")) return DeliveryStatus::Assigned;
    if (value == QStringLiteral("PICKED_UP")) return DeliveryStatus::PickedUp;
    if (value == QStringLiteral("DELIVERED")) return DeliveryStatus::Delivered;
    if (value == QStringLiteral("FAILED")) return DeliveryStatus::Failed;
    return DeliveryStatus::Waiting;
}

inline QString deliveryStatusLabel(DeliveryStatus status)
{
    switch (status) {
    case DeliveryStatus::Waiting: return QStringLiteral("待抢单");
    case DeliveryStatus::Assigned: return QStringLiteral("已接单");
    case DeliveryStatus::PickedUp: return QStringLiteral("已取餐");
    case DeliveryStatus::Delivered: return QStringLiteral("已送达");
    case DeliveryStatus::Failed: return QStringLiteral("配送失败");
    }
    return QStringLiteral("未知");
}

inline QString refundStatusToString(RefundStatus status)
{
    switch (status) {
    case RefundStatus::Pending: return QStringLiteral("PENDING");
    case RefundStatus::Approved: return QStringLiteral("APPROVED");
    case RefundStatus::Rejected: return QStringLiteral("REJECTED");
    }
    return QStringLiteral("PENDING");
}

inline RefundStatus refundStatusFromString(const QString &value)
{
    if (value == QStringLiteral("APPROVED")) return RefundStatus::Approved;
    if (value == QStringLiteral("REJECTED")) return RefundStatus::Rejected;
    return RefundStatus::Pending;
}

inline QString refundStatusLabel(RefundStatus status)
{
    switch (status) {
    case RefundStatus::Pending: return QStringLiteral("待审核");
    case RefundStatus::Approved: return QStringLiteral("已同意");
    case RefundStatus::Rejected: return QStringLiteral("已驳回");
    }
    return QStringLiteral("未知");
}

struct User {
    int id = 0;
    QString phone;
    QString name;
    QString passwordSalt;
    QString passwordHash;
    Role role = Role::Customer;
    QString status = QStringLiteral("ACTIVE");
    QDateTime createdAt;
};

struct Address {
    int id = 0;
    int customerId = 0;
    QString contact;
    QString phone;
    QString detail;
};

struct Store {
    int id = 0;
    int merchantId = 0;
    QString name;
    QString address;
    QString phone;
    QString announcement;
    double deliveryFee = 0.0;
    StoreStatus status = StoreStatus::Pending;
    QString businessHours;
};

struct Category {
    int id = 0;
    int storeId = 0;
    QString name;
    int sortNo = 0;
};

struct Dish {
    int id = 0;
    int storeId = 0;
    int categoryId = 0;
    QString name;
    QString description;
    double price = 0.0;
    int stock = 0;
    DishStatus status = DishStatus::OnShelf;
    int salesCount = 0;
};

struct CartItem {
    int dishId = 0;
    QString dishName;
    double price = 0.0;
    int quantity = 0;
    int stock = 0;
    DishStatus status = DishStatus::OnShelf;
    double subtotal = 0.0;
};

struct OrderItem {
    int dishId = 0;
    QString dishName;
    double unitPrice = 0.0;
    int quantity = 0;
    double subtotal = 0.0;
};

struct Order {
    int id = 0;
    QString orderNo;
    int customerId = 0;
    int storeId = 0;
    QString storeName;
    QString customerName;
    QString addressSnapshot;
    QString remark;
    double itemTotal = 0.0;
    double deliveryFee = 0.0;
    double totalAmount = 0.0;
    OrderStatus status = OrderStatus::PendingAccept;
    QString requestId;
    QDateTime createdAt;
    QDateTime acceptedAt;
    QDateTime completedAt;
};

struct DeliveryTask {
    int id = 0;
    int orderId = 0;
    int riderId = 0;
    DeliveryStatus status = DeliveryStatus::Waiting;
    int failureCount = 0;
    QDateTime assignedAt;
    QDateTime pickedAt;
    QDateTime deliveredAt;
    QString orderNo;
    QString storeName;
    QString customerName;
    QString address;
    double deliveryFee = 0.0;
};

struct RefundRequest {
    int id = 0;
    int orderId = 0;
    int customerId = 0;
    QString orderNo;
    QString storeName;
    QString customerName;
    QString reason;
    RefundStatus status = RefundStatus::Pending;
    double goodsRefund = 0.0;
    double deliveryRefund = 0.0;
    double platformCost = 0.0;
    double riderCompensation = 0.0;
    QDateTime createdAt;
    QDateTime reviewedAt;
};

struct OperationLog {
    int id = 0;
    int operatorId = 0;
    QString operatorName;
    Role operatorRole = Role::System;
    QString action;
    QString objectType;
    int objectId = 0;
    QString beforeValue;
    QString afterValue;
    QString reason;
    QDateTime createdAt;
};
