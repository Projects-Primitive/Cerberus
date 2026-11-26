#include "logindialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("CERBERUS - Login");
    setFixedSize(340, 300);
    setStyleSheet("QDialog { background-color: #0b1220; color: #e5e7eb; }"
                  "QLineEdit { background-color: #0f1729; border: 1px solid #1f2937;"
                  "            border-radius: 6px; padding: 8px; color: white; }"
                  "QPushButton { background-color: #2563eb; color: white; border: none;"
                  "              border-radius: 6px; padding: 10px; font-weight: bold; }"
                  "QPushButton:hover { background-color: #1d4ed8; }");

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(30, 25, 30, 25);

    QLabel *logo = new QLabel("CERBERUS");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 26px; font-weight: bold; color: #ef4444;");
    lay->addWidget(logo);

    userEdit = new QLineEdit;
    userEdit->setPlaceholderText("Username");
    lay->addWidget(userEdit);

    passEdit = new QLineEdit;
    passEdit->setPlaceholderText("Password");
    passEdit->setEchoMode(QLineEdit::Password);
    lay->addWidget(passEdit);

    errorLabel = new QLabel;
    errorLabel->setStyleSheet("color: #ef4444;");
    errorLabel->setAlignment(Qt::AlignCenter);
    lay->addWidget(errorLabel);

    QPushButton *loginButton = new QPushButton("Login");
    lay->addWidget(loginButton);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::checkLogin);
    connect(passEdit, &QLineEdit::returnPressed, this, &LoginDialog::checkLogin);
}

void LoginDialog::checkLogin()
{
    QSettings s("Cerberus", "Cerberus");
    QString user = s.value("login/username", "admin").toString();
    QString pass = s.value("login/password", "1234").toString();

    if (userEdit->text() == user && passEdit->text() == pass) {
        accept();
    } else {
        errorLabel->setText("Wrong username or password");
        passEdit->clear();
    }
}