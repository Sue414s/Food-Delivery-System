#pragma once

#include "../core/Entities.h"

#include <QList>
#include <QSqlQuery>
#include <QString>

class DeliveryService {
public:
    QList<DeliveryTask> availableTasks(QString *error = nullptr);
    QList<DeliveryTask> riderTasks(int riderId, bool activeOnly = false, QString *error = nullptr);
    bool grabTask(int riderId, int taskId, QString &error);
    bool assignRider(int adminId, int taskId, int riderId, QString &error);
    bool pickUp(int riderId, int taskId, QString &error);
    bool deliver(int riderId, int taskId, QString &error);
    bool reportFailure(int riderId, int taskId, const QString &reason, QString &error);

private:
    bool isRole(int userId, Role role);
    DeliveryTask readTask(const QSqlQuery &query);
};
