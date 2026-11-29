#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QString>

class LogService {
public:
    static bool log(int operatorId, Role role, const QString &action, const QString &objectType,
                    int objectId, const QString &beforeValue, const QString &afterValue,
                    const QString &reason, QString *error = nullptr);
    static QList<OperationLog> logs(int limit = 200, QString *error = nullptr);
    static QList<OperationLog> logsForMerchant(int merchantId, int limit = 200, QString *error = nullptr);
};
