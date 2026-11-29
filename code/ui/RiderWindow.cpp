#include "RiderWindow.h"
#include "UiHelpers.h"
#include "../services/DeliveryService.h"
#include "../services/StatsService.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

RiderWindow::RiderWindow(const User &user, QWidget *parent)
    : QMainWindow(parent), m_user(user)
{
    setWindowTitle(QStringLiteral("骑手端 - 外卖配送"));
    resize(1080, 720);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 14, 16, 14);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("骑手端 · 配送任务"), central);
    title->setObjectName(QStringLiteral("title"));
    auto *welcome = new QLabel(QStringLiteral("欢迎，%1").arg(m_user.name), central);
    welcome->setObjectName(QStringLiteral("subtitle"));
    m_statsLabel = new QLabel(central);
    m_statsLabel->setObjectName(QStringLiteral("subtitle"));
    auto *refresh = new QPushButton(QStringLiteral("刷新"), central);
    refresh->setProperty("secondary", true);
    auto *logout = new QPushButton(QStringLiteral("退出登录"), central);
    logout->setProperty("secondary", true);
    header->addWidget(title);
    header->addSpacing(10);
    header->addWidget(welcome);
    header->addSpacing(16);
    header->addWidget(m_statsLabel);
    header->addStretch();
    header->addWidget(refresh);
    header->addWidget(logout);
    root->addLayout(header);

    auto *tabs = new QTabWidget(central);
    root->addWidget(tabs, 1);

    auto *availableTab = new QWidget(tabs);
    auto *availableLayout = new QVBoxLayout(availableTab);
    availableLayout->setContentsMargins(10, 10, 10, 10);
    m_availableTable = new QTableWidget(availableTab);
    Ui::setupTable(m_availableTable, {QStringLiteral("ID"), QStringLiteral("订单号"),
                                      QStringLiteral("店铺"), QStringLiteral("顾客"),
                                      QStringLiteral("地址"), QStringLiteral("配送费"),
                                      QStringLiteral("失败次数")});
    m_availableTable->setColumnHidden(0, true);
    availableLayout->addWidget(m_availableTable);
    auto *grab = new QPushButton(QStringLiteral("抢单"), availableTab);
    auto *availableRefresh = new QPushButton(QStringLiteral("刷新可抢单"), availableTab);
    availableRefresh->setProperty("secondary", true);
    auto *availableButtons = new QHBoxLayout;
    availableButtons->addWidget(grab);
    availableButtons->addWidget(availableRefresh);
    availableButtons->addStretch();
    availableLayout->addLayout(availableButtons);
    tabs->addTab(availableTab, QStringLiteral("可抢单"));

    auto *mineTab = new QWidget(tabs);
    auto *mineLayout = new QVBoxLayout(mineTab);
    mineLayout->setContentsMargins(10, 10, 10, 10);
    m_mineTable = new QTableWidget(mineTab);
    Ui::setupTable(m_mineTable, {QStringLiteral("ID"), QStringLiteral("订单号"),
                                 QStringLiteral("店铺"), QStringLiteral("地址"),
                                 QStringLiteral("状态"), QStringLiteral("失败次数"),
                                 QStringLiteral("配送费")});
    m_mineTable->setColumnHidden(0, true);
    mineLayout->addWidget(m_mineTable);
    auto *pick = new QPushButton(QStringLiteral("已取餐"), mineTab);
    auto *done = new QPushButton(QStringLiteral("送达"), mineTab);
    auto *fail = new QPushButton(QStringLiteral("上报配送失败"), mineTab);
    fail->setProperty("danger", true);
    auto *mineRefresh = new QPushButton(QStringLiteral("刷新我的配送"), mineTab);
    mineRefresh->setProperty("secondary", true);
    auto *mineButtons = new QHBoxLayout;
    mineButtons->addWidget(pick);
    mineButtons->addWidget(done);
    mineButtons->addWidget(fail);
    mineButtons->addWidget(mineRefresh);
    mineButtons->addStretch();
    mineLayout->addLayout(mineButtons);
    tabs->addTab(mineTab, QStringLiteral("我的配送"));

    connect(refresh, &QPushButton::clicked, this, &RiderWindow::refreshAll);
    connect(logout, &QPushButton::clicked, this, &QWidget::close);
    connect(availableRefresh, &QPushButton::clicked, this, &RiderWindow::refreshAvailable);
    connect(mineRefresh, &QPushButton::clicked, this, &RiderWindow::refreshMine);
    connect(grab, &QPushButton::clicked, this, &RiderWindow::grabTask);
    connect(pick, &QPushButton::clicked, this, &RiderWindow::pickUp);
    connect(done, &QPushButton::clicked, this, &RiderWindow::deliver);
    connect(fail, &QPushButton::clicked, this, &RiderWindow::reportFailure);

    refreshAll();
}

void RiderWindow::refreshAll()
{
    refreshAvailable();
    refreshMine();
    StatsService stats;
    m_statsLabel->setText(QStringLiteral("今日完成 %1 单").arg(stats.riderCompleted(m_user.id)));
}

void RiderWindow::refreshAvailable()
{
    DeliveryService service;
    const QList<DeliveryTask> tasks = service.availableTasks();
    m_availableTable->setRowCount(tasks.size());
    for (int row = 0; row < tasks.size(); ++row) {
        const DeliveryTask &task = tasks.at(row);
        m_availableTable->setItem(row, 0, Ui::item(QString::number(task.id), task.id));
        m_availableTable->setItem(row, 1, Ui::item(task.orderNo));
        m_availableTable->setItem(row, 2, Ui::item(task.storeName));
        m_availableTable->setItem(row, 3, Ui::item(task.customerName));
        m_availableTable->setItem(row, 4, Ui::item(task.address));
        m_availableTable->setItem(row, 5, Ui::item(Ui::money(task.deliveryFee)));
        m_availableTable->setItem(row, 6, Ui::item(QString::number(task.failureCount)));
    }
}

void RiderWindow::refreshMine()
{
    DeliveryService service;
    const QList<DeliveryTask> tasks = service.riderTasks(m_user.id, true);
    m_mineTable->setRowCount(tasks.size());
    for (int row = 0; row < tasks.size(); ++row) {
        const DeliveryTask &task = tasks.at(row);
        m_mineTable->setItem(row, 0, Ui::item(QString::number(task.id), task.id));
        m_mineTable->setItem(row, 1, Ui::item(task.orderNo));
        m_mineTable->setItem(row, 2, Ui::item(task.storeName));
        m_mineTable->setItem(row, 3, Ui::item(task.address));
        m_mineTable->setItem(row, 4, Ui::item(deliveryStatusLabel(task.status)));
        m_mineTable->setItem(row, 5, Ui::item(QString::number(task.failureCount)));
        m_mineTable->setItem(row, 6, Ui::item(Ui::money(task.deliveryFee)));
    }
}

void RiderWindow::grabTask()
{
    const int id = Ui::selectedId(m_availableTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择可抢单任务"));
        return;
    }
    DeliveryService service;
    QString error;
    if (!service.grabTask(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    Ui::info(this, QStringLiteral("抢单成功，请尽快到店取餐"));
    refreshAll();
}

void RiderWindow::pickUp()
{
    const int id = Ui::selectedId(m_mineTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择配送任务"));
        return;
    }
    DeliveryService service;
    QString error;
    if (!service.pickUp(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshMine();
}

void RiderWindow::deliver()
{
    const int id = Ui::selectedId(m_mineTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择配送任务"));
        return;
    }
    if (!Ui::confirm(this, QStringLiteral("确认已经送达吗？"))) {
        return;
    }
    DeliveryService service;
    QString error;
    if (!service.deliver(m_user.id, id, error)) {
        Ui::error(this, error);
        return;
    }
    refreshAll();
}

void RiderWindow::reportFailure()
{
    const int id = Ui::selectedId(m_mineTable);
    if (id == 0) {
        Ui::error(this, QStringLiteral("请先选择配送任务"));
        return;
    }
    bool ok = false;
    const QString reason = QInputDialog::getText(this, QStringLiteral("上报配送失败"),
                                                 QStringLiteral("失败原因"), QLineEdit::Normal,
                                                 QStringLiteral("顾客地址无法找到"), &ok);
    if (!ok || reason.trimmed().isEmpty()) {
        return;
    }
    DeliveryService service;
    QString error;
    if (!service.reportFailure(m_user.id, id, reason, error)) {
        Ui::error(this, error);
        return;
    }
    refreshAll();
}
