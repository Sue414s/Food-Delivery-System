#pragma once

#include <QDateTime>
#include <QSqlDatabase>
#include <QString>

class DatabaseManager {
public:
    static DatabaseManager &instance();

    bool open(const QString &path, QString *error = nullptr);
    void close();
    bool isOpen() const;
    QSqlDatabase db() const;
    QString path() const;

    bool initSchema(QString *error = nullptr);
    bool seed(QString *error = nullptr);
    int lastInsertId() const;

    static QString nowText();
    static QString dateText(const QDateTime &dateTime);

private:
    DatabaseManager() = default;
    bool exec(const QString &sql, QString *error);

    QSqlDatabase m_db;
    QString m_path;
};
