#ifndef ALERT_H
#define ALERT_H

#include <QString>
#include <QDateTime>

class Alert
{
public:
    Alert();
    Alert(const QString &type, const QString &message, const QString &severity);

    int id() const;
    QString type() const;
    QString message() const;
    QString severity() const;
    QDateTime timestamp() const;
    bool acknowledged() const;

    void setId(int id);
    void setTimestamp(const QDateTime &time);
    void setAcknowledged(bool value);

private:
    int m_id = 0;
    QString m_type;
    QString m_message;
    QString m_severity;
    QDateTime m_timestamp;
    bool m_acknowledged = false;
};

#endif // ALERT_H