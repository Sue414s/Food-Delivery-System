#include "LoginDialog.h"
#include "UiHelpers.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("外卖点餐与配送系统 - 登录"));
    setMinimumWidth(390);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 22);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("外卖点餐与配送系统"), this);
    title->setObjectName(QStringLiteral("title"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("顾客、商家、配送人员、平台管理员统一入口"), this);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);

    auto *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet(QStringLiteral("color:#E5E7EB;"));
    layout->addWidget(line);

    auto *form = new QFormLayout;
    form->setSpacing(8);
    m_phone = new QLineEdit(this);
    m_phone->setPlaceholderText(QStringLiteral("请输入手机号"));
    m_phone->setMaxLength(11);
    m_password = new QLineEdit(this);
    m_password->setPlaceholderText(QStringLiteral("请输入密码"));
    m_password->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("手机号"), m_phone);
    form->addRow(QStringLiteral("密码"), m_password);
    layout->addLayout(form);

    auto *loginButton = new QPushButton(QStringLiteral("登录"), this);
    loginButton->setMinimumHeight(36);
    layout->addWidget(loginButton);

    auto *buttonRow = new QHBoxLayout;
    auto *registerButton = new QPushButton(QStringLiteral("注册顾客"), this);
    registerButton->setProperty("secondary", true);
    auto *merchantButton = new QPushButton(QStringLiteral("商家入驻申请"), this);
    merchantButton->setProperty("secondary", true);
    buttonRow->addWidget(registerButton);
    buttonRow->addWidget(merchantButton);
    layout->addLayout(buttonRow);

    auto *demo = new QLabel(
        QStringLiteral("演示账号：\n"
                       "顾客 13800000002 / customer123\n"
                       "商家 13800000001 / merchant123\n"
                       "骑手 13800000003 / rider123\n"
                       "管理员 13800000000 / admin123"),
        this);
    demo->setObjectName(QStringLiteral("subtitle"));
    demo->setStyleSheet(QStringLiteral("background:#FFFFFF; border:1px solid #E5E7EB; border-radius:6px; padding:8px;"));
    layout->addWidget(demo);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::login);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginDialog::login);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::openRegister);
    connect(merchantButton, &QPushButton::clicked, this, &LoginDialog::openMerchantApply);
}

void LoginDialog::login()
{
    QString error;
    if (!m_auth.login(m_phone->text(), m_password->text(), m_user, error)) {
        Ui::error(this, error);
        return;
    }
    accept();
}

void LoginDialog::openRegister()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("顾客注册"));
    dialog.setMinimumWidth(360);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *phone = new QLineEdit(&dialog);
    auto *name = new QLineEdit(&dialog);
    auto *password = new QLineEdit(&dialog);
    auto *confirm = new QLineEdit(&dialog);
    password->setEchoMode(QLineEdit::Password);
    confirm->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("手机号"), phone);
    form->addRow(QStringLiteral("姓名"), name);
    form->addRow(QStringLiteral("密码"), password);
    form->addRow(QStringLiteral("确认密码"), confirm);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("注册"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (password->text() != confirm->text()) {
            Ui::error(&dialog, QStringLiteral("两次输入的密码不一致"));
            return;
        }
        QString error;
        if (!m_auth.registerCustomer(phone->text(), password->text(), name->text(), error)) {
            Ui::error(&dialog, error);
            return;
        }
        Ui::info(&dialog, QStringLiteral("注册成功，请使用手机号登录"));
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void LoginDialog::openMerchantApply()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("商家入驻申请"));
    dialog.setMinimumWidth(400);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *phone = new QLineEdit(&dialog);
    auto *password = new QLineEdit(&dialog);
    password->setEchoMode(QLineEdit::Password);
    auto *name = new QLineEdit(&dialog);
    auto *storeName = new QLineEdit(&dialog);
    auto *address = new QLineEdit(&dialog);
    auto *storePhone = new QLineEdit(&dialog);
    auto *fee = new QDoubleSpinBox(&dialog);
    fee->setRange(0, 100);
    fee->setDecimals(2);
    fee->setValue(2.0);
    form->addRow(QStringLiteral("联系人手机号"), phone);
    form->addRow(QStringLiteral("登录密码"), password);
    form->addRow(QStringLiteral("联系人姓名"), name);
    form->addRow(QStringLiteral("店铺名称"), storeName);
    form->addRow(QStringLiteral("店铺地址"), address);
    form->addRow(QStringLiteral("店铺电话"), storePhone);
    form->addRow(QStringLiteral("配送费"), fee);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("提交申请"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        QString error;
        if (!m_auth.applyMerchant(phone->text(), password->text(), name->text(), storeName->text(),
                                  address->text(), storePhone->text(), fee->value(), error)) {
            Ui::error(&dialog, error);
            return;
        }
        Ui::info(&dialog, QStringLiteral("入驻申请已提交，等待平台管理员审核"));
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}
