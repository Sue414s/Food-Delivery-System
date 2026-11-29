#pragma once

#include <QCryptographicHash>
#include <QString>
#include <QUuid>

class Security {
public:
    static QString makeSalt()
    {
        return QUuid::createUuid().toString(QUuid::WithoutBraces);
    }

    static QString hashPassword(const QString &password, const QString &salt)
    {
        const QByteArray data = (salt + QStringLiteral(":") + password).toUtf8();
        return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
    }

    static bool verifyPassword(const QString &password, const QString &salt, const QString &expectedHash)
    {
        return hashPassword(password, salt) == expectedHash;
    }
};
