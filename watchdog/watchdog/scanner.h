#ifndef SCANNER_H
#define SCANNER_H

#include <QObject>
#include <QString>

class Scanner : public QObject
{
    Q_OBJECT
public:
    explicit Scanner(QObject *parent = nullptr);
    virtual ~Scanner() = default;

    virtual void start() = 0;
    virtual QString name() const = 0;
};

#endif // SCANNER_H
