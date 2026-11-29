#include "AdminWindow.h"
#include "UiHelpers.h"
#include "../core/DatabaseManager.h"
#include "../services/AuthService.h"
#include "../services/LogService.h"
#include "../services/OrderService.h"
#include "../services/RefundService.h"
#include "../services/StatsService.h"
#include "../services/StoreService.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

AdminWindow::AdminWindow(const User &user, QWidget *parent)
    : QMainWindow(parent), m_user(user)
{
    setWindowTitle(QStringLiteral("平台管理端 - 外卖点餐与配送系统"));
    resize(1200, 820);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 14, 16, 14);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("平台管理员 · 运营管理"), central);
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

    // 商家审核与店铺管理
    auto *storeTab = new QWidget(tabs);
    auto *storeLayout = new QVBoxLayout(storeTab);
    storeLayout->setContentsMargins(10, 10, 10, 10);
    auto *pendingGroup = new QGroupBox(QStringLiteral("待审核商家"), storeTab);
    auto *pendingLayout = new QVBoxLayout(pendingGroup);
    m_pendingStoresTable = new QTableWidget(pendingGroup);
    Ui::setupTable(m_pendingStoresTable, {QStringLiteral("ID"), QStringLiteral("店铺"),
                                          QStringLiteral("地址"), QStringLiteral("电话"),
                                          QStringLiteral("配送费")});
    m_pendingStoresTable->setColumnHidden(0, true);
    pendingLayout->addWidget(m_pendingStoresTable);
    auto *pendingActions = new QHBoxLayout;
    auto *approve = new QPushButton(QStringLiteral("审核通过"), pendingGroup);
    auto *reject = new QPushButton(QStringLiteral("驳回"), pendingGroup);
    reject->setProperty("secondary", true);
    pendingActions->addWidget(approve);
    pendingActions->addWidget(reject);
    pendingActions->addStretch();
    pendingLayout->addLayout(pendingActions);
    storeLayout->addWidget(pendingGroup, 1);

    auto *allGroup = new QGroupBox(QStringLiteral("全部店铺"), storeTab);
    auto *allLayout = new QVBoxLayout(allGroup);
    m_allStoresTable = new QTableWidget(allGroup);
    Ui::setupTable(m_allStoresTable, {QStringLiteral("ID"), QStringLiteral("店铺"),
                                      QStringLiteral("地址"), QStringLiteral("状态"),
                                      QStringLiteral("配送费")});
    m_allStoresTable->setColumnHidden(0, true);
    allLayout->addWidget(m_allStoresTable);
    auto *allActions = new QHBoxLayout;
    auto *ban = new QPushButton(QStringLiteral("封禁店铺"), allGroup);
    ban->setProperty("danger", true);
    auto *unban = new QPushButton(QStringLiteral("解封店铺"), allGroup);
    unban->setProperty("secondary", true);
    allActions->addWidget(ban);
    allActions->addWidget(unban);
    allActions->addStretch();
    allLayout->addLayout(allActions);
    storeLayout->addWidget(allGroup, 1);
    tabs->addTab(storeTab, QStringLiteral("商家审核 / 店铺"));

    // 用户管理
    auto *userTab = new QWidget(tabs);
    auto *userLayout = new QVBoxLayout(userTab);
    userLayout->setContentsMargins(10, 10, 10, 10);
    m_usersTable = new QTableWidget(userTab);
    Ui::setupTable(m_usersTable, {QStringLiteral("ID"), QStringLiteral("手机号"),
                                  QStringLiteral("姓名"), QStringLiteral("角色"),
                                  QStringLiteral("状态")});
    m_usersTable->setColumnHidden(0, true);
    userLayout->addWidget(m_usersTable);
    auto *userActions = new QHBoxLayout;
    auto *createRiderButton = new QPushButton(QStringLiteral("创建骑手账号"), userTab);
    auto *toggle = new QPushButton(QStringLiteral("启用 / 禁用"), userTab);
    toggle->setProperty("secondary", true);
    auto *userRefresh = new QPushButton(QStringLiteral("刷新"), userTab);
    userRefresh->setProperty("secondary", true);
    userActions->addWidget(createRiderButton);
    userActions->addWidget(toggle);
    userActions->addWidget(userRefresh);
    userActions->addStretch();
    userLayout->addLayout(userActions);
    tabs->addTab(userTab, QStringLiteral("用户管理"));

    // 订单与退款
    auto *orderTab = new QWidget(tabs);
    auto *orderLayout = new QVBoxLayout(orderTab);
    orderLayout->setContentsMargins(10, 10, 10, 10);
    auto *orderGroup = new QGroupBox(QStringLiteral("全部订单"), orderTab);
    auto *orderGroupLayout = new QVBoxLayout(orderGroup);
    m_ordersTable = new QTableWidget(orderGroup);
    Ui::setupTable(m_ordersTable, {QStringLiteral("ID"), QStringLiteral("订单号"),
                                   QStringLiteral("顾客"), QStringLiteral("店铺"),
                                   QStringLiteral("金额"), QStringLiteral("状态"),
                                   QStringLiteral("时间")});
    m_ordersTable->setColumnHidden(0, true);
    orderGroupLayout->addWidget(m_ordersTable);
    orderLayout->addWidget(orderGroup, 1);

    auto *refundGroup = new QGroupBox(QStringLiteral("退款审核"), orderTab);
    auto *refundLayout = new QVBoxLayout(refundGroup);
    m_refundsTable = new QTableWidget(refundGroup);
    Ui::setupTable(m_refundsTable, {QStringLiteral("ID"), QStringLiteral("订单号"),
                                    QStringLiteral("店铺"), QStringLiteral("顾客"),
                                    QStringLiteral("原因"), QStringLiteral("商品退款"),
                                    QStringLiteral("配送费退款"), QStringLiteral("状态")});
    m_refundsTable->setColumnHidden(0, true);
    refundLayout->addWidget(m_refundsTable);
    auto *refundActions = new QHBoxLayout;
    auto *approveRefundButton = new QPushButton(QStringLiteral("同意退款"), refundGroup);
    auto *rejectRefundButton = new QPushButton(QStringLiteral("驳回退款"), refundGroup);
    rejectRefundButton->setProperty("secondary", true);
    auto *refundRefresh = new QPushButton(QStringLiteral("刷新"), refundGroup);
    refundRefresh->setProperty("secondary", true);
    refundActions->addWidget(approveRefundButton);
    refundActions->addWidget(rejectRefundButton);
    refundActions->addWidget(refundRefresh);
    refundActions->addStretch();
    refundLayout->addLayout(refundActions);
    orderLayout->addWidget(refundGroup, 1);
    tabs->addTab(orderTab, QStringLiteral("订单与退款"));

    // 统计
    auto *statsTab = new QWidget(tabs);
    auto *statsLayout = new QVBoxLayout(statsTab);
    statsLayout->setContentsMargins(10, 10, 10, 10);
    m_statsLabel = new QLabel(statsTab);
    m_statsLabel->setObjectName(QStringLiteral("sectionTitle"));
    m_statsLabel->setStyleSheet(QStringLiteral("background:#FFFFFF; border:1px solid #E5E7EB; border-radius:8px; padding:14px;"));
    statsLayout->addWidget(m_statsLabel);
    m_sevenDayTable = new QTableWidget(statsTab);
    Ui::setupTable(m_sevenDayTable, {QStringLiteral("日期"), QStringLiteral("订单数")});
    statsLayout->addWidget(m_sevenDayTable);
    tabs->addTab(statsTab, QStringLiteral("统计"));

    // 日志
    auto *logTab = new QWidget(tabs);
    auto *logLayout = new QVBoxLayout(logTab);
    logLayout->setContentsMargins(10, 10, 10, 10);
    m_logsTable = new QTableWidget(logTab);
    Ui::setupTable(m_logsTable, {QStringLiteral("时间"), QStringLiteral("操作人"),
                                 QStringLiteral("角色"), QStringLiteral("动作"),
                                 QStringLiteral("对象"), QStringLiteral("原因")});
    logLayout->addWidget(m_logsTable);
    auto *logRefresh = new QPushButton(QStringLiteral("刷新日志"), logTab);
    logRefresh->setProperty("secondary", true);
    logLayout->addWidget(logRefresh, 0, Qt::AlignLeft);
    tabs->addTab(logTab, QStringLiteral("操作日志"));

    connect(refresh, &QPushButton::clicked, this, &AdminWindow::refreshAll);
    connect(logout, &QPushButton::clicked, this, &QWidget::close);
    connect(approve, &QPushButton::clicked, this, &AdminWindow::approveStore);
    connect(reject, &QPushButton::clicked, this, &AdminWindow::rejectStore);
    connect(ban, &QPushButton::clicked, this, &AdminWindow::banStore);
    connect(unban, &QPushButton::clicked, this, &AdminWindow::unbanStore);
    connect(createRiderButton, &QPushButton::clicked, this, &AdminWindow::createRider);
    connect(toggle, &QPushButton::clicked, this, &AdminWindow::toggleUser);
    connect(userRefresh, &QPushButton::clicked, this, &AdminWindow::refreshUsers);
    connect(approveRefundButton, &QPushButton::clicked, this, &AdminWindow::approveRefund);
    connect(rejectRefundButton, &QPushButton::clicked, this, &AdminWindow::rejectRefund);
    connect(refundRefresh, &QPushButton::clicked, this, &AdminWindow::refreshRefunds);
    connect(logRefresh, &QPushButton::clicked, this, &AdminWindow::refreshLogs);

    refreshAll();
}

void AdminWindow::refreshAll()
{
    refreshStores();
    refreshUsers();
    refreshOrders();
    refreshRefunds();
    refreshStats();
    refreshLogs();
}

void AdminWindow::refreshStores()
{
    StoreService service;
    const QList<Store> pending = service.pendingStores();
    m_pendingStoresTable->setRowCount(pending.size());
    for (int row = 0; row < pending.size(); ++row) {
        const Store &store = pending.at(row);
        m_pendingStoresTable->setItem(row, 0, Ui::item(QString::number(store.id), store.id));
        m_pendingStoresTable->setItem(row, 1, Ui::item(store.name));
        m_pendingStoresTable->setItem(row, 2, Ui::item(store.address));
        m_pendingStoresTable->setItem(row, 3, Ui::item(store.phone));
        m_pendingStoresTable->setItem(row, 4, Ui::item(Ui::money(store.deliveryFee)));
    }
    const QList<Store> all = service.allStores();
    m_allStoresTable->setRowCount(all.size());
    for (int row = 0; row < all.size(); ++row) {
        const Store &store = all.at(row);
        m_allStoresTable->setItem(row, 0, Ui::item(QString::number(store.id), store.id));
        m_allStoresTable->setItem(row, 1, Ui::item(store.name));
        m_allStoresTable->setItem(row, 2, Ui::item(store.address));
        m_allStoresTable->setItem(row, 3, Ui::item(storeStatusLabel(store.status)));
        m_allStoresTable->setItem(row, 4, Ui::item(Ui::money(store.deliveryFee)));
    }
}

void AdminWindow::refreshUsers()
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT id, phone, name, role, status FROM users ORDER BY id"))) {
        return;
    }
    m_usersTable->setRowCount(0);
    int row = 0;
    while (query.next()) {
        m_usersTable->insertRow(row);
        m_usersTable->setItem(row, 0, Ui::item(query.value(0).toString(), query.value(0).toInt()));
        m_usersTable->setItem(row, 1, Ui::item(query.value(1).toString()));
        m_usersTable->setItem(row, 2, Ui::item(query.value(2).toString()));
        m_usersTable->setItem(row, 3, Ui::item(roleLabel(roleFromString(query.value(3).toString()))));
        m_usersTable->setItem(row, 4, Ui::item(query.value(4).toString() == QStringLiteral("ACTIVE")
                                                   ? QStringLiteral("启用")
                                                   : QStringLiteral("禁用")));
        ++row;
    }
}

void AdminWindow::refreshOrders()
{
    OrderService service;
    const QList<Order> orders = service.allOrders();
    m_ordersTable->setRowCount(orders.size());
    for (int row = 0; row < orders.size(); ++row) {
        const Order &order = orders.at(row);
        m_ordersTable->setItem(row, 0, Ui::item(QString::number(order.id), order.id));
        m_ordersTable->setItem(row, 1, Ui::item(order.orderNo));
        m_ordersTable->setItem(row, 2, Ui::item(order.customerName));
        m_ordersTable->setItem(row, 3, Ui::item(order.storeName));
        m_ordersTable->setItem(row, 4, Ui::item(Ui::money(order.totalAmount)));
        m_ordersTable->setItem(row, 5, Ui::item(orderStatusLabel(order.status)));
        m_ordersTable->setItem(row, 6, Ui::item(order.createdAt.toString(QStringLiteral("MM-dd HH:mm"))));
    }
}

void AdminWindow::refreshRefunds()
{
    RefundService service;
    const QList<RefundRequest> refunds = service.allRefunds();
    m_refundsTable->setRowCount(refunds.size());
    for (int row = 0; row < refunds.size(); ++row) {
        const RefundRequest &request = refunds.at(row);
        m_refundsTable->setItem(row, 0, Ui::item(QString::number(request.id), request.id));
        m_refundsTable->setItem(row, 1, Ui::item(request.orderNo));
        m_refundsTable->setItem(row, 2, Ui::item(request.storeName));
        m_refundsTable->setItem(row, 3, Ui::item(request.customerName));
        m_refundsTable->setItem(row, 4, Ui::item(request.reason));
        m_refundsTable->setItem(row, 5, Ui::item(Ui::money(request.goodsRefund)));
        m_refundsTable->setItem(row, 6, Ui::item(Ui::money(request.deliveryRefund)));
        m_refundsTable->setItem(row, 7, Ui::item(refundStatusLabel(request.status)));
    }
}

void AdminWindow::refreshStats()
{
    StatsService service;
    const PlatformStats stats = service.platformDaily();
    m_statsLabel->setText(QStringLiteral("今日订单：%1    今日退款：%2    活跃商家：%3")
                              .arg(stats.orderCount)
                              .arg(stats.refundCount)
                              .arg(stats.activeMerchants));
    const QList<QPair<QString, int>> days = service.sevenDayOrders();
    m_sevenDayTable->setRowCount(days.size());
    for (int row = 0; row < days.size(); ++row) {
        m_sevenDayTable->setItem(row, 0, Ui::item(days.at(row).first));
        m_sevenDayTable->setItem(row, 1, Ui::item(QString::number(days.at(row).second)));
    }
}

void AdminWindow::refreshLogs()
{
    const QList<OperationLog> logs = LogService::logs(200);
    m_logsTable->setRowCount(logs.size());
    for (int row = 0; row < logs.size(); ++row) {
        const OperationLog &log = logs.at(row);
        m_logsTable->setItem(row, 0, Ui::item(log.createdAt.toString(QStringLiteral("MM-dd HH:mm:ss"))));
        m_logsTable->setItem(row, 1, Ui::item(log.operatorName));
        m_logsTable->setItem(row, 2, Ui::item(roleLabel(log.operatorRole)));
        m_logsTable->setItem(row, 3, Ui::item(log.action));
        m_logsTable->setItem(row, 4, Ui::item(QStringLiteral("%1 #%2").arg(log.objectType).arg(log.objectId)));
        m_logsTable->setItem(row, 5, Ui::item(log.reason));
    }
}

void AdminWindow::approveStore()
{
    const int id = Ui::selectedId(m_pendingStoresTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择待审核商家"));
        return;
    }
    StoreService service;
    QString error;
    if (!service.approveStore(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshStores();
}

void AdminWindow::rejectStore()
{
    const int id = Ui::selectedId(m_pendingStoresTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择待审核商家"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("驳回商家"),
                                                 QStringLiteral("驳回原因"), QLineEdit::Normal,
                                                 QStringLiteral("资料不完整"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    StoreService service;
    QString error;
    if (!service.rejectStore(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    refreshStores();
}

void AdminWindow::banStore()
{
    const int id = Ui::selectedId(m_allStoresTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择店铺"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("封禁店铺"),
                                                 QStringLiteral("封禁原因"), QLineEdit::Normal,
                                                 QStringLiteral("违规经营"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    StoreService service;
    QString error;
    if (!service.banStore(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    OrderService orders;
    QString orderError;
    orders.cancelPendingForStore(m_user.id, id, orderError);
    refreshAll();
}

void AdminWindow::unbanStore()
{
    const int id = Ui::selectedId(m_allStoresTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择店铺"));
        return;
    }
    StoreService service;
    QString error;
    if (!service.unbanStore(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshStores();
}

void AdminWindow::createRider()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("创建骑手账号"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *phone = new QLineEdit(&dialog);
    auto *name = new QLineEdit(&dialog);
    auto *password = new QLineEdit(&dialog);
    password->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("手机号"), phone);
    form->addRow(QStringLiteral("姓名"), name);
    form->addRow(QStringLiteral("初始密码"), password);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        AuthService auth;
        QString error;
        if (!auth.createRider(m_user.id, phone->text(), password->text(), name->text(), error)) {
            Ui::error(&dialog, error);
            return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) {
        refreshUsers();
    }
}

void AdminWindow::toggleUser()
{
    const int id = Ui::selectedId(m_usersTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择用户"));
        return;
    }
    if (id == m_user.id) {
        Ui::error(this, QStringLiteral("不能禁用当前登录的管理员账号"));
        return;
    }
    QTableWidgetItem *statusItem = m_usersTable->item(m_usersTable->currentRow(), 4);
    const bool active = statusItem && statusItem->text() == QStringLiteral("启用");
    AuthService auth;
    QString error;
    if (!auth.setUserStatus(m_user.id, id, active ? QStringLiteral("DISABLED") : QStringLiteral("ACTIVE"), error)) {
        Ui::error(this, error);
        return;
    }
    refreshUsers();
}

void AdminWindow::approveRefund()
{
    const int id = Ui::selectedId(m_refundsTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择退款申请"));
        return;
    }
    RefundService service;
    QString error;
    if (!service.reviewRefund(m_user.id, Role::Admin, id, true, QStringLiteral("管理员同意退款"), error)) {
        Ui::error(this, error);
        return;
    }
    refreshRefunds();
    refreshOrders();
}

void AdminWindow::rejectRefund()
{
    const int id = Ui::selectedId(m_refundsTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择退款申请"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("驳回退款"),
                                                 QStringLiteral("驳回原因"), QLineEdit::Normal,
                                                 QStringLiteral("不符合退款条件"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    RefundService service;
    QString error;
    if (!service.reviewRefund(m_user.id, Role::Admin, id, false, reason, error)) {
        Ui::error(this, error);
        return;
    }
    refreshRefunds();
}
