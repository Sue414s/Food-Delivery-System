#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QSqlQuery>
#include <QString>

class RefundService {
public:
    bool applyRefund(int customerId, int orderId, const QString &reason, QString &error);
    QList<RefundRequest> merchantRefunds(int merchantId, QString *error = nullptr);
    QList<RefundRequest> allRefunds(QString *error = nullptr);
    bool reviewRefund(int reviewerId, Role reviewerRole, int requestId, bool approve,
                      const QString &comment, QString &error);

private:
    RefundRequest readRefund(const QSqlQuery &query);
    bool reviewerOwnsRefund(int reviewerId, Role role, int orderId);
};
