#pragma once

#include <QList>
#include <QPair>
#include <QString>

struct MerchantStats {
    int orderCount = 0;
    double revenue = 0.0;
    QList<QPair<QString, int>> topDishes;
};

struct PlatformStats {
    int orderCount = 0;
    int refundCount = 0;
    int activeMerchants = 0;
};

class StatsService {
public:
    MerchantStats merchantDaily(int merchantId, QString *error = nullptr);
    PlatformStats platformDaily(QString *error = nullptr);
    int riderCompleted(int riderId, QString *error = nullptr);
    QList<QPair<QString, int>> sevenDayOrders(QString *error = nullptr);
};
