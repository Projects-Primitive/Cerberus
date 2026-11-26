#include "alert.h"

Alert::Alert()
{
}

Alert::Alert(const QString &type, const QString &message, const QString &severity)
    : m_type(type),
    m_message(message),
    m_severity(severity),
    m_timestamp(QDateTime::currentDateTime())
{
}

int Alert::id() const { return m_id; }
QString Alert::type() const { return m_type; }
QString Alert::message() const { return m_message; }
QString Alert::severity() const { return m_severity; }
QDateTime Alert::timestamp() const { return m_timestamp; }
bool Alert::acknowledged() const { return m_acknowledged; }

void Alert::setId(int id) { m_id = id; }
void Alert::setTimestamp(const QDateTime &time) { m_timestamp = time; }
void Alert::setAcknowledged(bool value) { m_acknowledged = value; }