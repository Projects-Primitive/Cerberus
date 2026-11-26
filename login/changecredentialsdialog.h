#ifndef CHANGECREDENTIALSDIALOG_H
#define CHANGECREDENTIALSDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;

class ChangeCredentialsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ChangeCredentialsDialog(QWidget *parent = nullptr);

private slots:
    void save();

private:
    QLineEdit *currentPassEdit;
    QLineEdit *newUserEdit;
    QLineEdit *newPassEdit;
    QLabel *messageLabel;
};

#endif // CHANGECREDENTIALSDIALOG_H