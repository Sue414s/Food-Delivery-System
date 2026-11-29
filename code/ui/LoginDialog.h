#pragma once

#include "../core/Entities.h"
#include "../services/AuthService.h"

#include <QDialog>

class QLineEdit;

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    User currentUser() const { return m_user; }

private slots:
    void login();
    void openRegister();
    void openMerchantApply();

private:
    AuthService m_auth;
    User m_user;
    QLineEdit *m_phone = nullptr;
    QLineEdit *m_password = nullptr;
};
