#pragma once

#include "../core/Entities.h"

#include <QMainWindow>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QTableWidget;
class QTextEdit;

class MerchantWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MerchantWindow(const User &user, QWidget *parent = nullptr);

private slots:
    void refreshAll();
    void refreshOrders();
    void refreshDishes();
    void refreshStore();
    void refreshRefunds();
    void acceptOrder();
    void rejectOrder();
    void finishPreparing();
    void requestDelivery();
    void addDish();
    void editDish();
    void changeStock();
    void toggleShelf();
    void addCategory();
    void saveStore();
    void toggleStatus();
    void approveRefund();
    void rejectRefund();

private:
    bool loadStore();
    void showDishDialog(const Dish &dish, bool isNew);

    User m_user;
    Store m_store;
    bool m_storeLoaded = false;
    QTableWidget *m_ordersTable = nullptr;
    QTableWidget *m_dishesTable = nullptr;
    QTableWidget *m_refundsTable = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_addressEdit = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QDoubleSpinBox *m_feeSpin = nullptr;
    QLineEdit *m_hoursEdit = nullptr;
    QTextEdit *m_announcementEdit = nullptr;
    QComboBox *m_statusCombo = nullptr;
};
