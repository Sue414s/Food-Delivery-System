#pragma once

#include "../core/Entities.h"

#include <QMainWindow>

class QLabel;
class QTableWidget;

class AdminWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit AdminWindow(const User &user, QWidget *parent = nullptr);

private slots:
    void refreshAll();
    void refreshStores();
    void refreshUsers();
    void refreshOrders();
    void refreshRefunds();
    void refreshStats();
    void refreshLogs();
    void approveStore();
    void rejectStore();
    void banStore();
    void unbanStore();
    void createRider();
    void toggleUser();
    void approveRefund();
    void rejectRefund();

private:
    User m_user;
    QTableWidget *m_pendingStoresTable = nullptr;
    QTableWidget *m_allStoresTable = nullptr;
    QTableWidget *m_usersTable = nullptr;
    QTableWidget *m_ordersTable = nullptr;
    QTableWidget *m_refundsTable = nullptr;
    QTableWidget *m_sevenDayTable = nullptr;
    QTableWidget *m_logsTable = nullptr;
    QLabel *m_statsLabel = nullptr;
};
