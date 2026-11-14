#ifndef SCANNER_H
#define SCANNER_H

#include <QObject>

class Scanner : public QObject
{
    Q_OBJECT
public:
    explicit Scanner(QObject *parent = nullptr);

signals:
};

#endif // SCANNER_H
