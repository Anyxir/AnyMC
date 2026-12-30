#include "DiscordStatus.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QUuid>
#include <QtEndian>

namespace
{
enum Opcode : quint32
{
    Handshake = 0,
    Frame = 1
};
}

DiscordStatus::DiscordStatus(QObject* parent, QString pipe)
    : QObject(parent), m_pipe(std::move(pipe))
{
    connect(&m_socket, &QLocalSocket::connected, this, [this]() {
        send(Handshake, { { "v", 1 }, { "client_id", m_applicationId } });
    });
    // La premiere reponse dit que Discord est pret ; les suivantes accusent
    // reception.
    connect(&m_socket, &QLocalSocket::readyRead, this, [this]() {
        m_socket.readAll();
        if (m_activity.isEmpty())
        {
            return;
        }
        send(Frame,
             { { "cmd", "SET_ACTIVITY" },
               { "nonce", QUuid::createUuid().toString(QUuid::WithoutBraces) },
               { "args",
                 QJsonObject{ { "pid", QCoreApplication::applicationPid() },
                              { "activity", m_activity } } } });
        m_activity = {};
    });
}

void DiscordStatus::show(const QString& applicationId, const QString& details,
                         const QString& state)
{
    clear();
    if (applicationId.isEmpty())
    {
        return;
    }
    m_applicationId = applicationId;
    m_activity = { { "details", details },
                   { "state", state },
                   { "timestamps",
                     QJsonObject{ { "start",
                                    QDateTime::currentSecsSinceEpoch() } } } };
    m_socket.connectToServer(m_pipe);
}

void DiscordStatus::clear()
{
    m_activity = {};
    m_socket.abort();
}

void DiscordStatus::send(quint32 opcode, const QJsonObject& payload)
{
    const QByteArray body =
        QJsonDocument(payload).toJson(QJsonDocument::Compact);
    const quint32 header[]{ qToLittleEndian(opcode),
                            qToLittleEndian(quint32(body.size())) };
    m_socket.write(reinterpret_cast<const char*>(header), sizeof(header));
    m_socket.write(body);
}

#include "moc_DiscordStatus.cpp"
