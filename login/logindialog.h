// Include guard: ei header file ekbar-er beshi include hobe na
#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

// QDialog include kora hoyeche, karon Login window ekta dialog (popup window)
#include <QDialog>

// Forward declaration:QLineEdit(username/password box) ar QLabel (text/error message) pore
class QLineEdit;
class QLabel;

// Login window (popup), QDialog theke bana
class LoginDialog : public QDialog
{
    Q_OBJECT   // button click (signal/slot) cholar jonno lage

public:
    // Window toiri hole eta cholbe. explicit = vul-e auto-convert hobe na
    // parent = nullptr mane kono parent window nai
    explicit LoginDialog(QWidget *parent = nullptr);

private slots:
    void checkLogin();   // Login chaple cholbe, username/password check kore

private:
    QLineEdit *userEdit;   // username box
    QLineEdit *passEdit;   // password box
    QLabel *errorLabel;    // vul hole error dekhay
};

#endif // LOGINDIALOG_H