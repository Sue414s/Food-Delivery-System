#pragma once

#include "../core/Entities.h"

#include <QMainWindow>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;
class QTabWidget;

class CustomerWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit CustomerWindow(const User &user, QWidget *parent = nullptr);

private slots:
    void refreshAll();
    void refreshStores();
    void refreshMenu();
    void refreshCart();
    void refreshOrders();
    void refreshAddresses();
    void addToCart();
    void updateCartQuantity();
    void removeCartItem();
    void clearCart();
    void addAddress();
    void deleteAddress();
    void placeOrder();
    void cancelOrder();
    void confirmOrder();
    void applyRefund();
    void showOrderDetails();

private:
    int currentStoreId() const;
    void loadStoreMenu(int storeId);

    User m_user;
    QComboBox *m_storeCombo = nullptr;
    QLabel *m_storeInfo = nullptr;
    QTableWidget *m_menuTable = nullptr;
    QSpinBox *m_quantity = nullptr;
    QTableWidget *m_cartTable = nullptr;
    QComboBox *m_addressCombo = nullptr;
    QLineEdit *m_remark = nullptr;
    QLabel *m_totalLabel = nullptr;
    QTableWidget *m_ordersTable = nullptr;
    QTableWidget *m_addressTable = nullptr;
    QTabWidget *m_tabs = nullptr;
};
