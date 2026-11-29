#include "../core/DatabaseManager.h"
#include "../services/AuthService.h"
#include "../ui/AdminWindow.h"
#include "../ui/CustomerWindow.h"
#include "../ui/MerchantWindow.h"
#include "../ui/RiderWindow.h"

#include <QtTest>

class UiTest : public QObject {
    Q_OBJECT

private:
    User login(const QString &phone, const QString &password)
    {
        AuthService auth;
        User user;
        QString error;
        auth.login(phone, password, user, error);
        return user;
    }

private slots:
    void initTestCase()
    {
        QString error;
        QVERIFY2(DatabaseManager::instance().open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(DatabaseManager::instance().initSchema(&error), qPrintable(error));
        QVERIFY2(DatabaseManager::instance().seed(&error), qPrintable(error));
    }

    void cleanupTestCase()
    {
        DatabaseManager::instance().close();
    }

    void customerWindowConstructs()
    {
        const User user = login(QStringLiteral("13800000002"), QStringLiteral("customer123"));
        QVERIFY(user.id > 0);
        CustomerWindow window(user);
        window.show();
        QTest::qWait(30);
        QVERIFY(window.isVisible());
        window.close();
    }

    void merchantWindowConstructs()
    {
        const User user = login(QStringLiteral("13800000001"), QStringLiteral("merchant123"));
        QVERIFY(user.id > 0);
        MerchantWindow window(user);
        window.show();
        QTest::qWait(30);
        QVERIFY(window.isVisible());
        window.close();
    }

    void riderWindowConstructs()
    {
        const User user = login(QStringLiteral("13800000003"), QStringLiteral("rider123"));
        QVERIFY(user.id > 0);
        RiderWindow window(user);
        window.show();
        QTest::qWait(30);
        QVERIFY(window.isVisible());
        window.close();
    }

    void adminWindowConstructs()
    {
        const User user = login(QStringLiteral("13800000000"), QStringLiteral("admin123"));
        QVERIFY(user.id > 0);
        AdminWindow window(user);
        window.show();
        QTest::qWait(30);
        QVERIFY(window.isVisible());
        window.close();
    }
};

QTEST_MAIN(UiTest)
#include "test_ui.moc"
