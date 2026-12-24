#include "changecredentialsdialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>

ChangeCredentialsDialog::ChangeCredentialsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Change Login");
    setFixedSize(340, 330);
    setStyleSheet("QDialog { background-color: #0b1220; color: #e5e7eb; }"//pura window
                  "QLabel { color: #e5e7eb; }"
                  "QLineEdit { background-color: #0f1729; border: 1px solid #1f2937;"//login window
                  "            border-radius: 6px; padding: 8px; color: white; }"
                  "QPushButton { background-color: #2563eb; color: white; border: none;"//login button
                  "              border-radius: 6px; padding: 10px; font-weight: bold; }"
                  "QPushButton:hover { background-color: #1d4ed8; }");

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(30, 25, 30, 25);

    QLabel *title = new QLabel("Change Login");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 20px; font-weight: bold;");
    lay->addWidget(title);

    currentPassEdit = new QLineEdit;
    currentPassEdit->setPlaceholderText("Current password");
    currentPassEdit->setEchoMode(QLineEdit::Password);
    lay->addWidget(currentPassEdit);

    newUserEdit = new QLineEdit;
    newUserEdit->setPlaceholderText("New username");
    lay->addWidget(newUserEdit);

    newPassEdit = new QLineEdit;
    newPassEdit->setPlaceholderText("New password");
    newPassEdit->setEchoMode(QLineEdit::Password); //jeta keyboard e type korba oita screen e dekhano
    lay->addWidget(newPassEdit); //screen e jora lagai

    messageLabel = new QLabel; //new pass set hoyer por additional messege show
    messageLabel->setAlignment(Qt::AlignCenter);
    lay->addWidget(messageLabel);

    QPushButton *saveButton = new QPushButton("Save");
    lay->addWidget(saveButton);
    connect(saveButton, &QPushButton::clicked, this, &ChangeCredentialsDialog::save);
}

void ChangeCredentialsDialog::save()
{
    QSettings s("Cerberus", "Cerberus");
    QString oldPass = s.value("login/password", "1234").toString();

    if (currentPassEdit->text() != oldPass) {
        messageLabel->setStyleSheet("color: #ef4444;");
        messageLabel->setText("Current password is wrong");
        return;
    }
    if (newUserEdit->text().trimmed().isEmpty() || newPassEdit->text().isEmpty()) {
        messageLabel->setStyleSheet("color: #ef4444;");
        messageLabel->setText("Username and password cannot be empty");
        return;
    }

    s.setValue("login/username", newUserEdit->text().trimmed());
    s.setValue("login/password", newPassEdit->text());
    messageLabel->setStyleSheet("color: #22c55e;");
    messageLabel->setText("Saved! Use new login next time.");
}