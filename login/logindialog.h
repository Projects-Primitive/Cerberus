#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

private slots:
    void checkLogin();

private:
    QLineEdit *userEdit;
    QLineEdit *passEdit;
    QLabel *errorLabel;
};

#endif // LOGINDIALOG_H