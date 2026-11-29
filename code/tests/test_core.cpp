#include "../core/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QtTest>

class CoreTest : public QObject {
    Q_OBJECT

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

    void seedCounts()
    {
        auto scalar = [](const QString &sql) {
            QSqlQuery query(DatabaseManager::instance().db());
            if (!query.exec(sql) || !query.next()) {
                return -1;
            }
            return query.value(0).toInt();
        };
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM users")), 5);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stores")), 2);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM dishes")), 5);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM orders")), 3);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM delivery_tasks")), 2);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM operation_logs")), 2);
    }

    void passwordHashIsNotPlainText()
    {
        QSqlQuery query(DatabaseManager::instance().db());
        QVERIFY(query.exec(QStringLiteral("SELECT password_hash FROM users WHERE phone='13800000002'")));
        QVERIFY(query.next());
        const QString hash = query.value(0).toString();
        QVERIFY(!hash.isEmpty());
        QVERIFY(hash != QStringLiteral("customer123"));
        QCOMPARE(hash.size(), 64);
    }
};

QTEST_GUILESS_MAIN(CoreTest)
#include "test_core.moc"
