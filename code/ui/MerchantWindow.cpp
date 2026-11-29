#include "MerchantWindow.h"
#include "UiHelpers.h"
#include "../services/MenuService.h"
#include "../services/OrderService.h"
#include "../services/RefundService.h"
#include "../services/StoreService.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>

MerchantWindow::MerchantWindow(const User &user, QWidget *parent)
    : QMainWindow(parent), m_user(user)
{
    setWindowTitle(QStringLiteral("商家端 - 外卖点餐与配送系统"));
    resize(1180, 800);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 14, 16, 14);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("商家端 · 店铺管理"), central);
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

    auto *tabs = new QTabWidget(central);
    root->addWidget(tabs, 1);

    // 订单管理
    auto *ordersTab = new QWidget(tabs);
    auto *ordersLayout = new QVBoxLayout(ordersTab);
    ordersLayout->setContentsMargins(10, 10, 10, 10);
    m_ordersTable = new QTableWidget(ordersTab);
    Ui::setupTable(m_ordersTable, {QStringLiteral("ID"), QStringLiteral("订单号"), QStringLiteral("顾客"),
                                   QStringLiteral("地址"), QStringLiteral("金额"), QStringLiteral("状态"),
                                   QStringLiteral("时间")});
    m_ordersTable->setColumnHidden(0, true);
    ordersLayout->addWidget(m_ordersTable);
    auto *orderActions = new QHBoxLayout;
    auto *accept = new QPushButton(QStringLiteral("接单"), ordersTab);
    auto *reject = new QPushButton(QStringLiteral("拒单"), ordersTab);
    reject->setProperty("danger", true);
    auto *finish = new QPushButton(QStringLiteral("制作完成"), ordersTab);
    auto *deliver = new QPushButton(QStringLiteral("叫配送"), ordersTab);
    auto *orderRefresh = new QPushButton(QStringLiteral("刷新订单"), ordersTab);
    orderRefresh->setProperty("secondary", true);
    orderActions->addWidget(accept);
    orderActions->addWidget(reject);
    orderActions->addWidget(finish);
    orderActions->addWidget(deliver);
    orderActions->addWidget(orderRefresh);
    orderActions->addStretch();
    ordersLayout->addLayout(orderActions);
    tabs->addTab(ordersTab, QStringLiteral("订单管理"));

    // 菜品管理
    auto *dishTab = new QWidget(tabs);
    auto *dishLayout = new QVBoxLayout(dishTab);
    dishLayout->setContentsMargins(10, 10, 10, 10);
    m_dishesTable = new QTableWidget(dishTab);
    Ui::setupTable(m_dishesTable, {QStringLiteral("ID"), QStringLiteral("菜品"), QStringLiteral("分类"),
                                   QStringLiteral("价格"), QStringLiteral("库存"), QStringLiteral("状态")});
    m_dishesTable->setColumnHidden(0, true);
    dishLayout->addWidget(m_dishesTable);
    auto *dishActions = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("新增菜品"), dishTab);
    auto *edit = new QPushButton(QStringLiteral("编辑菜品"), dishTab);
    edit->setProperty("secondary", true);
    auto *stock = new QPushButton(QStringLiteral("修改库存"), dishTab);
    stock->setProperty("secondary", true);
    auto *shelf = new QPushButton(QStringLiteral("上架/下架"), dishTab);
    shelf->setProperty("secondary", true);
    auto *category = new QPushButton(QStringLiteral("新增分类"), dishTab);
    category->setProperty("secondary", true);
    dishActions->addWidget(add);
    dishActions->addWidget(edit);
    dishActions->addWidget(stock);
    dishActions->addWidget(shelf);
    dishActions->addWidget(category);
    dishActions->addStretch();
    dishLayout->addLayout(dishActions);
    tabs->addTab(dishTab, QStringLiteral("菜品管理"));

    // 店铺设置
    auto *storeTab = new QWidget(tabs);
    auto *storeLayout = new QVBoxLayout(storeTab);
    storeLayout->setContentsMargins(10, 10, 10, 10);
    auto *storeGroup = new QGroupBox(QStringLiteral("店铺信息"), storeTab);
    auto *form = new QFormLayout(storeGroup);
    m_nameEdit = new QLineEdit(storeGroup);
    m_addressEdit = new QLineEdit(storeGroup);
    m_phoneEdit = new QLineEdit(storeGroup);
    m_feeSpin = new QDoubleSpinBox(storeGroup);
    m_feeSpin->setRange(0, 100);
    m_feeSpin->setDecimals(2);
    m_hoursEdit = new QLineEdit(storeGroup);
    m_announcementEdit = new QTextEdit(storeGroup);
    m_announcementEdit->setMaximumHeight(90);
    m_statusCombo = new QComboBox(storeGroup);
    m_statusCombo->addItem(QStringLiteral("营业中"), static_cast<int>(StoreStatus::Open));
    m_statusCombo->addItem(QStringLiteral("休息中"), static_cast<int>(StoreStatus::Resting));
    form->addRow(QStringLiteral("店铺名称"), m_nameEdit);
    form->addRow(QStringLiteral("店铺地址"), m_addressEdit);
    form->addRow(QStringLiteral("联系电话"), m_phoneEdit);
    form->addRow(QStringLiteral("配送费"), m_feeSpin);
    form->addRow(QStringLiteral("营业时间"), m_hoursEdit);
    form->addRow(QStringLiteral("店铺公告"), m_announcementEdit);
    form->addRow(QStringLiteral("营业状态"), m_statusCombo);
    auto *save = new QPushButton(QStringLiteral("保存店铺设置"), storeGroup);
    auto *status = new QPushButton(QStringLiteral("切换营业状态"), storeGroup);
    status->setProperty("secondary", true);
    auto *storeButtons = new QHBoxLayout;
    storeButtons->addWidget(save);
    storeButtons->addWidget(status);
    storeButtons->addStretch();
    form->addRow(storeButtons);
    storeLayout->addWidget(storeGroup);
    storeLayout->addStretch();
    tabs->addTab(storeTab, QStringLiteral("店铺设置"));

    // 退款审核
    auto *refundTab = new QWidget(tabs);
    auto *refundLayout = new QVBoxLayout(refundTab);
    refundLayout->setContentsMargins(10, 10, 10, 10);
    m_refundsTable = new QTableWidget(refundTab);
    Ui::setupTable(m_refundsTable, {QStringLiteral("ID"), QStringLiteral("订单号"), QStringLiteral("顾客"),
                                    QStringLiteral("原因"), QStringLiteral("商品退款"),
                                    QStringLiteral("配送费退款"), QStringLiteral("状态")});
    m_refundsTable->setColumnHidden(0, true);
    refundLayout->addWidget(m_refundsTable);
    auto *refundActions = new QHBoxLayout;
    auto *approve = new QPushButton(QStringLiteral("同意退款"), refundTab);
    auto *refuse = new QPushButton(QStringLiteral("驳回退款"), refundTab);
    refuse->setProperty("secondary", true);
    auto *refundRefresh = new QPushButton(QStringLiteral("刷新"), refundTab);
    refundRefresh->setProperty("secondary", true);
    refundActions->addWidget(approve);
    refundActions->addWidget(refuse);
    refundActions->addWidget(refundRefresh);
    refundActions->addStretch();
    refundLayout->addLayout(refundActions);
    tabs->addTab(refundTab, QStringLiteral("退款审核"));

    connect(refresh, &QPushButton::clicked, this, &MerchantWindow::refreshAll);
    connect(logout, &QPushButton::clicked, this, &QWidget::close);
    connect(accept, &QPushButton::clicked, this, &MerchantWindow::acceptOrder);
    connect(reject, &QPushButton::clicked, this, &MerchantWindow::rejectOrder);
    connect(finish, &QPushButton::clicked, this, &MerchantWindow::finishPreparing);
    connect(deliver, &QPushButton::clicked, this, &MerchantWindow::requestDelivery);
    connect(orderRefresh, &QPushButton::clicked, this, &MerchantWindow::refreshOrders);
    connect(add, &QPushButton::clicked, this, &MerchantWindow::addDish);
    connect(edit, &QPushButton::clicked, this, &MerchantWindow::editDish);
    connect(stock, &QPushButton::clicked, this, &MerchantWindow::changeStock);
    connect(shelf, &QPushButton::clicked, this, &MerchantWindow::toggleShelf);
    connect(category, &QPushButton::clicked, this, &MerchantWindow::addCategory);
    connect(save, &QPushButton::clicked, this, &MerchantWindow::saveStore);
    connect(status, &QPushButton::clicked, this, &MerchantWindow::toggleStatus);
    connect(approve, &QPushButton::clicked, this, &MerchantWindow::approveRefund);
    connect(refuse, &QPushButton::clicked, this, &MerchantWindow::rejectRefund);
    connect(refundRefresh, &QPushButton::clicked, this, &MerchantWindow::refreshRefunds);

    refreshAll();
}

bool MerchantWindow::loadStore()
{
    StoreService service;
    QString error;
    m_storeLoaded = service.merchantStore(m_user.id, m_store, error);
    if (!m_storeLoaded) {
        Ui::error(this, error);
    }
    return m_storeLoaded;
}

void MerchantWindow::refreshAll()
{
    if (!loadStore()) {
        return;
    }
    refreshOrders();
    refreshDishes();
    refreshStore();
    refreshRefunds();
}

void MerchantWindow::refreshOrders()
{
    if (!m_storeLoaded) {
        return;
    }
    OrderService service;
    const QList<Order> orders = service.merchantOrders(m_user.id);
    m_ordersTable->setRowCount(orders.size());
    for (int row = 0; row < orders.size(); ++row) {
        const Order &order = orders.at(row);
        m_ordersTable->setItem(row, 0, Ui::item(QString::number(order.id), order.id));
        m_ordersTable->setItem(row, 1, Ui::item(order.orderNo));
        m_ordersTable->setItem(row, 2, Ui::item(order.customerName));
        m_ordersTable->setItem(row, 3, Ui::item(order.addressSnapshot));
        m_ordersTable->setItem(row, 4, Ui::item(Ui::money(order.totalAmount)));
        m_ordersTable->setItem(row, 5, Ui::item(orderStatusLabel(order.status)));
        m_ordersTable->setItem(row, 6, Ui::item(order.createdAt.toString(QStringLiteral("MM-dd HH:mm"))));
    }
}

void MerchantWindow::refreshDishes()
{
    if (!m_storeLoaded) {
        return;
    }
    MenuService menu;
    QMap<int, QString> categoryNames;
    for (const Category &category : menu.categories(m_store.id)) {
        categoryNames.insert(category.id, category.name);
    }
    const QList<Dish> dishes = menu.dishes(m_store.id);
    m_dishesTable->setRowCount(dishes.size());
    for (int row = 0; row < dishes.size(); ++row) {
        const Dish &dish = dishes.at(row);
        m_dishesTable->setItem(row, 0, Ui::item(QString::number(dish.id), dish.id));
        m_dishesTable->setItem(row, 1, Ui::item(dish.name));
        m_dishesTable->setItem(row, 2, Ui::item(categoryNames.value(dish.categoryId)));
        m_dishesTable->setItem(row, 3, Ui::item(Ui::money(dish.price)));
        m_dishesTable->setItem(row, 4, Ui::item(QString::number(dish.stock)));
        auto *statusItem = Ui::item(dish.stock > 0 ? dishStatusLabel(dish.status)
                                                   : QStringLiteral("售罄"));
        statusItem->setData(Qt::UserRole, static_cast<int>(dish.status));
        m_dishesTable->setItem(row, 5, statusItem);
    }
}

void MerchantWindow::refreshStore()
{
    if (!m_storeLoaded) {
        return;
    }
    m_nameEdit->setText(m_store.name);
    m_addressEdit->setText(m_store.address);
    m_phoneEdit->setText(m_store.phone);
    m_feeSpin->setValue(m_store.deliveryFee);
    m_hoursEdit->setText(m_store.businessHours);
    m_announcementEdit->setPlainText(m_store.announcement);
    const int index = m_statusCombo->findData(static_cast<int>(m_store.status));
    if (index >= 0) {
        m_statusCombo->setCurrentIndex(index);
    }
}

void MerchantWindow::refreshRefunds()
{
    if (!m_storeLoaded) {
        return;
    }
    RefundService service;
    const QList<RefundRequest> refunds = service.merchantRefunds(m_user.id);
    m_refundsTable->setRowCount(refunds.size());
    for (int row = 0; row < refunds.size(); ++row) {
        const RefundRequest &request = refunds.at(row);
        m_refundsTable->setItem(row, 0, Ui::item(QString::number(request.id), request.id));
        m_refundsTable->setItem(row, 1, Ui::item(request.orderNo));
        m_refundsTable->setItem(row, 2, Ui::item(request.customerName));
        m_refundsTable->setItem(row, 3, Ui::item(request.reason));
        m_refundsTable->setItem(row, 4, Ui::item(Ui::money(request.goodsRefund)));
        m_refundsTable->setItem(row, 5, Ui::item(Ui::money(request.deliveryRefund)));
        m_refundsTable->setItem(row, 6, Ui::item(refundStatusLabel(request.status)));
    }
}

void MerchantWindow::acceptOrder()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    OrderService service;
    QString error;
    if (!service.acceptOrder(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
}

void MerchantWindow::rejectOrder()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("拒单"),
                                                 QStringLiteral("拒单原因"), QLineEdit::Normal,
                                                 QStringLiteral("食材售罄"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    OrderService service;
    QString error;
    if (!service.rejectOrder(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
}

void MerchantWindow::finishPreparing()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    OrderService service;
    QString error;
    if (!service.finishPreparing(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
}

void MerchantWindow::requestDelivery()
{
    const int id = Ui::selectedId(m_ordersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择订单"));
        return;
    }
    OrderService service;
    QString error;
    if (!service.requestDelivery(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshOrders();
    Ui::info(this, QStringLiteral("已发起配送，订单进入配送池"));
}

void MerchantWindow::showDishDialog(const Dish &dish, bool isNew)
{
    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? QStringLiteral("新增菜品") : QStringLiteral("编辑菜品"));
    dialog.setMinimumWidth(400);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *name = new QLineEdit(&dialog);
    name->setText(dish.name);
    auto *description = new QLineEdit(&dialog);
    description->setText(dish.description);
    auto *price = new QDoubleSpinBox(&dialog);
    price->setRange(0, 9999);
    price->setDecimals(2);
    price->setValue(dish.price);
    auto *stock = new QSpinBox(&dialog);
    stock->setRange(0, 99999);
    stock->setValue(dish.stock);
    auto *category = new QComboBox(&dialog);
    MenuService menu;
    for (const Category &item : menu.categories(m_store.id)) {
        category->addItem(item.name, item.id);
    }
    auto *status = new QComboBox(&dialog);
    status->addItem(QStringLiteral("已上架"), static_cast<int>(DishStatus::OnShelf));
    status->addItem(QStringLiteral("已下架"), static_cast<int>(DishStatus::OffShelf));
    form->addRow(QStringLiteral("菜品名称"), name);
    form->addRow(QStringLiteral("描述"), description);
    form->addRow(QStringLiteral("分类"), category);
    form->addRow(QStringLiteral("价格"), price);
    form->addRow(QStringLiteral("库存"), stock);
    form->addRow(QStringLiteral("状态"), status);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        Dish value = dish;
        value.name = name->text().trimmed();
        value.description = description->text().trimmed();
        value.categoryId = category->currentData().toInt();
        value.price = price->value();
        value.stock = stock->value();
        value.status = static_cast<DishStatus>(status->currentData().toInt());
        QString error;
        const bool ok = isNew ? menu.addDish(m_user.id, m_store.id, value, error)
                              : menu.updateDish(m_user.id, value, error);
        if (!ok) {
            Ui::error(&dialog, error);
            return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) {
        refreshDishes();
    }
}

void MerchantWindow::addDish()
{
    Dish dish;
    dish.status = DishStatus::OnShelf;
    MenuService menu;
    const QList<Category> categories = menu.categories(m_store.id);
    if (!categories.isEmpty()) {
        dish.categoryId = categories.first().id;
    }
    showDishDialog(dish, true);
}

void MerchantWindow::editDish()
{
    const int id = Ui::selectedId(m_dishesTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择菜品"));
        return;
    }
    MenuService menu;
    for (const Dish &dish : menu.dishes(m_store.id)) {
        if (dish.id == id) {
            showDishDialog(dish, false);
            return;
        }
    }
}

void MerchantWindow::changeStock()
{
    const int id = Ui::selectedId(m_dishesTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择菜品"));
        return;
    }
    bool ok = false;
    const int stock = QInputDialog::getInt(this, QStringLiteral("修改库存"),
                                           QStringLiteral("请输入新的库存"), 0, 0, 99999, 1, &ok);
    if (!ok) {
        return;
    }
    MenuService menu;
    QString error;
    if (!menu.changeStock(m_user.id, id, stock, error)) {
        Ui::error(this, error);
        return;
    }
    refreshDishes();
}

void MerchantWindow::toggleShelf()
{
    const int id = Ui::selectedId(m_dishesTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择菜品"));
        return;
    }
    QTableWidgetItem *statusItem = m_dishesTable->item(m_dishesTable->currentRow(), 5);
    const bool onShelf = statusItem
        && static_cast<DishStatus>(statusItem->data(Qt::UserRole).toInt()) == DishStatus::OnShelf;
    MenuService menu;
    QString error;
    if (!menu.changeStatus(m_user.id, id, onShelf ? DishStatus::OffShelf : DishStatus::OnShelf, error)) {
        Ui::error(this, error);
        return;
    }
    refreshDishes();
}

void MerchantWindow::addCategory()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("新增分类"),
                                               QStringLiteral("分类名称"), QLineEdit::Normal,
                                               QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) {
        return;
    }
    MenuService menu;
    QString error;
    if (!menu.addCategory(m_user.id, m_store.id, name, error)) {
        Ui::error(this, error);
        return;
    }
    refreshDishes();
}

void MerchantWindow::saveStore()
{
    if (!m_storeLoaded) {
        return;
    }
    Store value = m_store;
    value.name = m_nameEdit->text().trimmed();
    value.address = m_addressEdit->text().trimmed();
    value.phone = m_phoneEdit->text().trimmed();
    value.deliveryFee = m_feeSpin->value();
    value.businessHours = m_hoursEdit->text().trimmed();
    value.announcement = m_announcementEdit->toPlainText();
    StoreService service;
    QString error;
    if (!service.updateStore(m_user.id, value, error)) {
        Ui::error(this, error);
        return;
    }
    Ui::info(this, QStringLiteral("店铺设置已保存"));
    loadStore();
    refreshStore();
}

void MerchantWindow::toggleStatus()
{
    if (!m_storeLoaded) {
        return;
    }
    const StoreStatus status = static_cast<StoreStatus>(m_statusCombo->currentData().toInt());
    StoreService service;
    QString error;
    if (!service.setStatus(m_user.id, status, error)) {
        Ui::error(this, error);
        return;
    }
    loadStore();
    refreshStore();
}

void MerchantWindow::approveRefund()
{
    const int id = Ui::selectedId(m_refundsTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择退款申请"));
        return;
    }
    RefundService service;
    QString error;
    if (!service.reviewRefund(m_user.id, Role::Merchant, id, true, QStringLiteral("商家同意退款"), error)) {
        Ui::error(this, error);
        return;
    }
    refreshRefunds();
    refreshOrders();
}

void MerchantWindow::rejectRefund()
{
    const int id = Ui::selectedId(m_refundsTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择退款申请"));
        return;
    }
    bool ok = false;
    const QString comment = QInputDialog::getText(this, QStringLiteral("驳回退款"),
                                                  QStringLiteral("驳回原因"), QLineEdit::Normal,
                                                  QStringLiteral("不符合退款条件"), &ok);
    if (!ok || comment.trimmed().isEmpty()) {
        return;
    }
    RefundService service;
    QString error;
    if (!service.reviewRefund(m_user.id, Role::Merchant, id, false, comment, error)) {
        Ui::error(this, error);
        return;
    }
    refreshRefunds();
}
