#include "CustomerWindow.h"
#include "UiHelpers.h"
#include "../core/DatabaseManager.h"
#include "../services/CartService.h"
#include "../services/MenuService.h"
#include "../services/OrderService.h"
#include "../services/RefundService.h"
#include "../services/StoreService.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

CustomerWindow::CustomerWindow(const User &user, QWidget *parent)
    : QMainWindow(parent), m_user(user)
{
    setWindowTitle(QStringLiteral("顾客端 - 外卖点餐与配送系统"));
    resize(1120, 780);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("顾客端 · 点餐"), central);
    title->setObjectName(QStringLiteral("title"));
    auto *welcome = new QLabel(QStringLiteral("欢迎，%1").arg(m_user.name), central);
    welcome->setObjectName(QStringLiteral("subtitle"));
    auto *refresh = new QPushButton(QStringLiteral("刷新"), central);
    refresh->setProperty("secondary", true);
    auto *logout = new QPushButton(QStringLiteral("退出登录"), central);
    logout->setProperty("secondary", true);
    header->addWidget(title);
    header->addSpacing(10);
    header->addWidget(welcome);
    header->addStretch();
    header->addWidget(refresh);
    header->addWidget(logout);
    root->addLayout(header);

    m_tabs = new QTabWidget(central);
    root->addWidget(m_tabs, 1);

    // 点餐页
    auto *orderTab = new QWidget(m_tabs);
    auto *orderLayout = new QVBoxLayout(orderTab);
    orderLayout->setContentsMargins(10, 10, 10, 10);
    orderLayout->setSpacing(8);

    auto *storeRow = new QHBoxLayout;
    storeRow->addWidget(new QLabel(QStringLiteral("店铺"), orderTab));
    m_storeCombo = new QComboBox(orderTab);
    m_storeCombo->setMinimumWidth(220);
    m_storeInfo = new QLabel(orderTab);
    m_storeInfo->setObjectName(QStringLiteral("subtitle"));
    storeRow->addWidget(m_storeCombo);
    storeRow->addWidget(m_storeInfo, 1);
    orderLayout->addLayout(storeRow);

    auto *menuGroup = new QGroupBox(QStringLiteral("菜单"), orderTab);
    auto *menuLayout = new QVBoxLayout(menuGroup);
    m_menuTable = new QTableWidget(menuGroup);
    Ui::setupTable(m_menuTable, {QStringLiteral("ID"), QStringLiteral("菜品"), QStringLiteral("分类"),
                                 QStringLiteral("价格"), QStringLiteral("库存"), QStringLiteral("状态")});
    m_menuTable->setColumnHidden(0, true);
    menuLayout->addWidget(m_menuTable);
    auto *menuActions = new QHBoxLayout;
    menuActions->addWidget(new QLabel(QStringLiteral("数量"), menuGroup));
    m_quantity = new QSpinBox(menuGroup);
    m_quantity->setRange(1, 99);
    auto *addButton = new QPushButton(QStringLiteral("加入购物车"), menuGroup);
    menuActions->addWidget(m_quantity);
    menuActions->addWidget(addButton);
    menuActions->addStretch();
    menuLayout->addLayout(menuActions);
    orderLayout->addWidget(menuGroup, 3);

    auto *cartGroup = new QGroupBox(QStringLiteral("购物车"), orderTab);
    auto *cartLayout = new QVBoxLayout(cartGroup);
    m_cartTable = new QTableWidget(cartGroup);
    Ui::setupTable(m_cartTable, {QStringLiteral("ID"), QStringLiteral("菜品"), QStringLiteral("单价"),
                                 QStringLiteral("数量"), QStringLiteral("小计")});
    m_cartTable->setColumnHidden(0, true);
    cartLayout->addWidget(m_cartTable);
    auto *cartActions = new QHBoxLayout;
    auto *editQty = new QPushButton(QStringLiteral("修改数量"), cartGroup);
    editQty->setProperty("secondary", true);
    auto *remove = new QPushButton(QStringLiteral("删除"), cartGroup);
    remove->setProperty("secondary", true);
    auto *clear = new QPushButton(QStringLiteral("清空"), cartGroup);
    clear->setProperty("danger", true);
    cartActions->addWidget(editQty);
    cartActions->addWidget(remove);
    cartActions->addWidget(clear);
    cartActions->addStretch();
    cartLayout->addLayout(cartActions);

    auto *checkoutRow = new QHBoxLayout;
    checkoutRow->addWidget(new QLabel(QStringLiteral("收货地址"), cartGroup));
    m_addressCombo = new QComboBox(cartGroup);
    m_addressCombo->setMinimumWidth(300);
    auto *addAddressButton = new QPushButton(QStringLiteral("新增地址"), cartGroup);
    addAddressButton->setProperty("secondary", true);
    checkoutRow->addWidget(m_addressCombo);
    checkoutRow->addWidget(addAddressButton);
    checkoutRow->addSpacing(12);
    checkoutRow->addWidget(new QLabel(QStringLiteral("备注"), cartGroup));
    m_remark = new QLineEdit(cartGroup);
    m_remark->setPlaceholderText(QStringLiteral("少辣，不要香菜"));
    checkoutRow->addWidget(m_remark, 1);
    cartLayout->addLayout(checkoutRow);

    auto *totalRow = new QHBoxLayout;
    m_totalLabel = new QLabel(QStringLiteral("合计：¥0.00"), cartGroup);
    m_totalLabel->setObjectName(QStringLiteral("sectionTitle"));
    auto *placeOrderButton = new QPushButton(QStringLiteral("提交订单"), cartGroup);
    totalRow->addWidget(m_totalLabel);
    totalRow->addStretch();
    totalRow->addWidget(placeOrderButton);
    cartLayout->addLayout(totalRow);
    orderLayout->addWidget(cartGroup, 2);

    m_tabs->addTab(orderTab, QStringLiteral("点餐"));

    // 订单页
    auto *ordersTab = new QWidget(m_tabs);
    auto *ordersLayout = new QVBoxLayout(ordersTab);
    ordersLayout->setContentsMargins(10, 10, 10, 10);
    m_ordersTable = new QTableWidget(ordersTab);
    Ui::setupTable(m_ordersTable, {QStringLiteral("ID"), QStringLiteral("订单号"), QStringLiteral("店铺"),
                                   QStringLiteral("金额"), QStringLiteral("状态"), QStringLiteral("下单时间")});
    m_ordersTable->setColumnHidden(0, true);
    ordersLayout->addWidget(m_ordersTable);
    auto *orderActions = new QHBoxLayout;
    auto *refreshOrders = new QPushButton(QStringLiteral("刷新订单"), ordersTab);
    refreshOrders->setProperty("secondary", true);
    auto *cancel = new QPushButton(QStringLiteral("取消订单"), ordersTab);
    auto *confirm = new QPushButton(QStringLiteral("确认收货"), ordersTab);
    auto *refund = new QPushButton(QStringLiteral("申请退款"), ordersTab);
    auto *detail = new QPushButton(QStringLiteral("查看明细"), ordersTab);
    detail->setProperty("secondary", true);
    orderActions->addWidget(refreshOrders);
    orderActions->addWidget(cancel);
    orderActions->addWidget(confirm);
    orderActions->addWidget(refund);
    orderActions->addWidget(detail);
    orderActions->addStretch();
    ordersLayout->addLayout(orderActions);
    m_tabs->addTab(ordersTab, QStringLiteral("我的订单"));

    // 地址页
    auto *addressTab = new QWidget(m_tabs);
    auto *addressLayout = new QVBoxLayout(addressTab);
    addressLayout->setContentsMargins(10, 10, 10, 10);
    m_addressTable = new QTableWidget(addressTab);
    Ui::setupTable(m_addressTable, {QStringLiteral("ID"), QStringLiteral("联系人"), QStringLiteral("电话"),
                                    QStringLiteral("详细地址")});
    m_addressTable->setColumnHidden(0, true);
    addressLayout->addWidget(m_addressTable);
    auto *addressActions = new QHBoxLayout;
    auto *addAddress = new QPushButton(QStringLiteral("新增地址"), addressTab);
    auto *deleteAddress = new QPushButton(QStringLiteral("删除地址"), addressTab);
    deleteAddress->setProperty("secondary", true);
    addressActions->addWidget(addAddress);
    addressActions->addWidget(deleteAddress);
    addressActions->addStretch();
    addressLayout->addLayout(addressActions);
    m_tabs->addTab(addressTab, QStringLiteral("收货地址"));

    connect(refresh, &QPushButton::clicked, this, &CustomerWindow::refreshAll);
    connect(logout, &QPushButton::clicked, this, &QWidget::close);
    connect(m_storeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshMenu(); });
    connect(addButton, &QPushButton::clicked, this, &CustomerWindow::addToCart);
    connect(editQty, &QPushButton::clicked, this, &CustomerWindow::updateCartQuantity);
    connect(remove, &QPushButton::clicked, this, &CustomerWindow::removeCartItem);
    connect(clear, &QPushButton::clicked, this, &CustomerWindow::clearCart);
    connect(addAddressButton, &QPushButton::clicked, this, &CustomerWindow::addAddress);
    connect(placeOrderButton, &QPushButton::clicked, this, &CustomerWindow::placeOrder);
    connect(refreshOrders, &QPushButton::clicked, this, &CustomerWindow::refreshOrders);
    connect(cancel, &QPushButton::clicked, this, &CustomerWindow::cancelOrder);
    connect(confirm, &QPushButton::clicked, this, &CustomerWindow::confirmOrder);
    connect(refund, &QPushButton::clicked, this, &CustomerWindow::applyRefund);
    connect(detail, &QPushButton::clicked, this, &CustomerWindow::showOrderDetails);
    connect(addAddress, &QPushButton::clicked, this, &CustomerWindow::addAddress);
    connect(deleteAddress, &QPushButton::clicked, this, &CustomerWindow::deleteAddress);

    refreshAll();
}

int CustomerWindow::currentStoreId() const
{
    return m_storeCombo->currentData().toInt();
}

void CustomerWindow::refreshAll()
{
    refreshStores();
    refreshAddresses();
    refreshOrders();
}

void CustomerWindow::refreshStores()
{
    const int previous = currentStoreId();
    m_storeCombo->blockSignals(true);
    m_storeCombo->clear();
    StoreService stores;
    const QList<Store> list = stores.openStores();
    for (const Store &store : list) {
        m_storeCombo->addItem(QStringLiteral("%1（%2）").arg(store.name, storeStatusLabel(store.status)), store.id);
        if (store.id == previous) {
            m_storeCombo->setCurrentIndex(m_storeCombo->count() - 1);
        }
    }
    m_storeCombo->blockSignals(false);
    if (list.isEmpty()) {
        m_storeInfo->setText(QStringLiteral("暂无营业中的店铺"));
        m_menuTable->setRowCount(0);
        return;
    }
    refreshMenu();
}

void CustomerWindow::loadStoreMenu(int storeId)
{
    m_menuTable->setRowCount(0);
    if (storeId == 0) {
        return;
    }
    StoreService stores;
    Store store;
    QString error;
    if (stores.storeById(storeId, store, error)) {
        m_storeInfo->setText(QStringLiteral("评分 4.8 · 配送费 %1 · %2")
                                 .arg(Ui::money(store.deliveryFee), store.announcement));
    }
    MenuService menu;
    QMap<int, QString> categoryNames;
    for (const Category &category : menu.categories(storeId)) {
        categoryNames.insert(category.id, category.name);
    }
    const QList<Dish> dishes = menu.dishes(storeId, true);
    m_menuTable->setRowCount(dishes.size());
    for (int row = 0; row < dishes.size(); ++row) {
        const Dish &dish = dishes.at(row);
        m_menuTable->setItem(row, 0, Ui::item(QString::number(dish.id), dish.id));
        m_menuTable->setItem(row, 1, Ui::item(dish.name));
        m_menuTable->setItem(row, 2, Ui::item(categoryNames.value(dish.categoryId)));
        m_menuTable->setItem(row, 3, Ui::item(Ui::money(dish.price)));
        m_menuTable->setItem(row, 4, Ui::item(dish.stock > 0 ? QString::number(dish.stock) : QStringLiteral("售罄")));
        m_menuTable->setItem(row, 5, Ui::item(dish.stock > 0 ? QStringLiteral("可售") : QStringLiteral("售罄")));
    }
}

void CustomerWindow::refreshMenu()
{
    loadStoreMenu(currentStoreId());
    refreshCart();
}

void CustomerWindow::refreshCart()
{
    const int storeId = currentStoreId();
    CartService cart;
    QList<CartItem> items;
    QString error;
    if (!cart.loadCart(m_user.id, storeId, items, error)) {
        m_cartTable->setRowCount(0);
        m_totalLabel->setText(QStringLiteral("合计：¥0.00"));
        return;
    }
    m_cartTable->setRowCount(items.size());
    for (int row = 0; row < items.size(); ++row) {
        const CartItem &item = items.at(row);
        m_cartTable->setItem(row, 0, Ui::item(QString::number(item.dishId), item.dishId));
        m_cartTable->setItem(row, 1, Ui::item(item.dishName));
        m_cartTable->setItem(row, 2, Ui::item(Ui::money(item.price)));
        m_cartTable->setItem(row, 3, Ui::item(QString::number(item.quantity)));
        m_cartTable->setItem(row, 4, Ui::item(Ui::money(item.subtotal)));
    }
    m_totalLabel->setText(QStringLiteral("合计：%1").arg(Ui::money(cart.total(items))));
}

void CustomerWindow::refreshOrders()
{
    OrderService orders;
    orders.autoCancelTimeout();
    orders.autoComplete();
    const QList<Order> list = orders.customerOrders(m_user.id);
    m_ordersTable->setRowCount(list.size());
    for (int row = 0; row < list.size(); ++row) {
        const Order &order = list.at(row);
        m_ordersTable->setItem(row, 0, Ui::item(QString::number(order.id), order.id));
        m_ordersTable->setItem(row, 1, Ui::item(order.orderNo));
        m_ordersTable->setItem(row, 2, Ui::item(order.storeName));
        m_ordersTable->setItem(row, 3, Ui::item(Ui::money(order.totalAmount)));
        m_ordersTable->setItem(row, 4, Ui::item(orderStatusLabel(order.status)));
        m_ordersTable->setItem(row, 5, Ui::item(order.createdAt.toString(QStringLiteral("MM-dd HH:mm"))));
    }
}

void CustomerWindow::refreshAddresses()
{
    m_addressCombo->clear();
    m_addressTable->setRowCount(0);
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
        "SELECT id, contact, phone, detail FROM addresses WHERE customer_id = ? ORDER BY id"));
    query.addBindValue(m_user.id);
    if (!query.exec()) {
        return;
    }
    int row = 0;
    while (query.next()) {
        const int id = query.value(0).toInt();
        const QString contact = query.value(1).toString();
        const QString phone = query.value(2).toString();
        const QString detail = query.value(3).toString();
        m_addressCombo->addItem(QStringLiteral("%1 %2 / %3").arg(contact, phone, detail), id);
        m_addressTable->insertRow(row);
        m_addressTable->setItem(row, 0, Ui::item(QString::number(id), id));
        m_addressTable->setItem(row, 1, Ui::item(contact));
        m_addressTable->setItem(row, 2, Ui::item(phone));
        m_addressTable->setItem(row, 3, Ui::item(detail));
        ++row;
    }
}

void CustomerWindow::addToCart()
{
    const int storeId = currentStoreId();
    const int dishId = Ui::selectedId(m_menuTable);
    if (storeId == 0 || dishId == 0) {
        Ui::error(this, QStringLiteral("请先选择菜品"));
        return;
    }
    CartService cart;
    QString error;
    if (!cart.addItem(m_user.id, storeId, dishId, m_quantity->value(), error)) {
        Ui::error(this, error);
        return;
    }
    refreshCart();
}

void CustomerWindow::updateCartQuantity()
{
    const int dishId = Ui::selectedId(m_cartTable);
    if (dishId == 0) {
        Ui::error(this, QStringLiteral("请先选择购物车菜品"));
        return;
    }
    bool ok = false;
    const int quantity = QInputDialog::getInt(this, QStringLiteral("修改数量"),
                                              QStringLiteral("请输入数量"), 1, 1, 99, 1, &ok);
    if (!ok) {
        return;
    }
    CartService cart;
    QString error;
    if (!cart.updateQuantity(m_user.id, dishId, quantity, error)) {
        Ui::error(this, error);
        return;
    }
    refreshCart();
}

void CustomerWindow::removeCartItem()
{
    const int dishId = Ui::selectedId(m_cartTable);
    if (dishId == 0) {
        return;
    }
    CartService cart;
    QString error;
    if (!cart.removeItem(m_user.id, dishId, error)) {
        Ui::error(this, error);
        return;
    }
    refreshCart();
}

void CustomerWindow::clearCart()
{
    if (!Ui::confirm(this, QStringLiteral("确定清空购物车吗？"))) {
        return;
    }
    CartService cart;
    QString error;
    if (!cart.clear(m_user.id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshCart();
}

void CustomerWindow::addAddress()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("新增收货地址"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *contact = new QLineEdit(&dialog);
    auto *phone = new QLineEdit(&dialog);
    auto *detail = new QLineEdit(&dialog);
    form->addRow(QStringLiteral("联系人"), contact);
    form->addRow(QStringLiteral("电话"), phone);
    form->addRow(QStringLiteral("详细地址"), detail);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (contact->text().trimmed().isEmpty() || detail->text().trimmed().isEmpty()) {
            Ui::error(&dialog, QStringLiteral("联系人和地址不能为空"));
            return;
        }
        QSqlQuery query(DatabaseManager::instance().db());
        query.prepare(QStringLiteral(
            "INSERT INTO addresses(customer_id, contact, phone, detail) VALUES(?, ?, ?, ?)"));
        query.addBindValue(m_user.id);
        query.addBindValue(contact->text().trimmed());
        query.addBindValue(phone->text().trimmed());
        query.addBindValue(detail->text().trimmed());
        if (!query.exec()) {
            Ui::error(&dialog, query.lastError().text());
            return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) {
        refreshAddresses();
    }
}

void CustomerWindow::deleteAddress()
{
    const int id = Ui::selectedId(m_addressTable);
    if (id == 0) {
        return;
    }
    if (!Ui::confirm(this, QStringLiteral("确定删除该地址吗？"))) {
        return;
    }
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("DELETE FROM addresses WHERE id = ? AND customer_id = ?"));
    query.addBindValue(id);
    query.addBindValue(m_user.id);
    query.exec();
    refreshAddresses();
}

void CustomerWindow::placeOrder()
{
    const int storeId = currentStoreId();
    const int addressId = m_addressCombo->currentData().toInt();
    if (storeId == 0 || addressId == 0) {
        Ui::error(this, QStringLiteral("请选择店铺和收货地址"));
        return;
    }
    OrderService service;
    Order order;
    QString error;
    const QString requestId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!service.placeOrder(m_user.id, storeId, addressId, m_remark->text(), requestId, order, error)) {
        Ui::error(this, error);
        return;
    }
    Ui::info(this, QStringLiteral("下单成功，订单号：%1").arg(order.orderNo));
    m_remark->clear();
    refreshCart();
    refreshOrders();
    m_tabs->setCurrentIndex(1);
}

void CustomerWindow::cancelOrder()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("取消订单"),
                                                 QStringLiteral("取消原因"), QLineEdit::Normal,
                                                 QStringLiteral("不想要了"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    OrderService service;
    QString error;
    if (!service.cancelOrder(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
}

void CustomerWindow::confirmOrder()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    if (!Ui::confirm(this, QStringLiteral("确认已收到餐品吗？"))) {
        return;
    }
    OrderService service;
    QString error;
    if (!service.confirmReceipt(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
}

void CustomerWindow::applyRefund()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("申请退款"),
                                                 QStringLiteral("退款原因"), QLineEdit::Normal,
                                                 QStringLiteral("不想要了"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    RefundService service;
    QString error;
    if (!service.applyRefund(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    Ui::info(this, QStringLiteral("退款申请已提交，等待商家或管理员审核"));
    refreshOrders();
}

void CustomerWindow::showOrderDetails()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        return;
    }
    OrderService service;
    const Order order = service.orderById(id);
    const QList<OrderItem> items = service.itemsForOrder(id);
    QString text = QStringLiteral("订单号：%1\n店铺：%2\n状态：%3\n地址：%4\n\n")
                       .arg(order.orderNo, order.storeName, orderStatusLabel(order.status),
                            order.addressSnapshot);
    for (const OrderItem &item : items) {
        text += QStringLiteral("%1 x%2  %3\n").arg(item.dishName).arg(item.quantity)
                    .arg(Ui::money(item.subtotal));
    }
    text += QStringLiteral("\n商品小计：%1\n配送费：%2\n合计：%3")
                .arg(Ui::money(order.itemTotal), Ui::money(order.deliveryFee), Ui::money(order.totalAmount));
    QMessageBox::information(this, QStringLiteral("订单明细"), text);
}
