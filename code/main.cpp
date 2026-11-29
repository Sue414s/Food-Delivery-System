#include "core/DatabaseManager.h"
#include "ui/AdminWindow.h"
#include "ui/CustomerWindow.h"
#include "ui/LoginDialog.h"
#include "ui/MerchantWindow.h"
#include "ui/RiderWindow.h"
#include "ui/Style.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("外卖点餐与配送系统"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));
    app.setStyle(QStringLiteral("Fusion"));
    app.setStyleSheet(Style::appStyle());

    const QString databasePath = QCoreApplication::applicationDirPath() + QStringLiteral("/food_delivery.db");
    QString error;
    auto &database = DatabaseManager::instance();
    if (!database.open(databasePath, &error)
        || !database.initSchema(&error)
        || !database.seed(&error)) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库初始化失败"), error);
        return 1;
    }

    LoginDialog login;
    if (login.exec() != QDialog::Accepted) {
        database.close();
        return 0;
    }

    const User user = login.currentUser();
    QMainWindow *window = nullptr;
    switch (user.role) {
    case Role::Customer:
        window = new CustomerWindow(user);
        break;
    case Role::Merchant:
        window = new MerchantWindow(user);
        break;
    case Role::Rider:
        window = new RiderWindow(user);
        break;
    case Role::Admin:
        window = new AdminWindow(user);
        break;
    case Role::System:
        break;
    }
    if (!window) {
        QMessageBox::critical(nullptr, QStringLiteral("登录失败"), QStringLiteral("不支持的账号角色"));
        database.close();
        return 1;
    }
    window->show();
    const int result = app.exec();
    delete window;
    database.close();
    return result;
}
