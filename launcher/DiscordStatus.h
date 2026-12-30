/* AnyMC Launcher — statut de la partie en cours dans Discord.
 *
 * Parle au client Discord local par son canal nomme ; rien n'est envoye si
 * Discord n'est pas ouvert ou si aucune application n'est configuree.
 */
#pragma once

#include <QJsonObject>
#include <QLocalSocket>
#include <QString>

class DiscordStatus : public QObject
{
    Q_OBJECT

public:
    explicit DiscordStatus(QObject* parent = nullptr,
                           QString pipe = QStringLiteral("discord-ipc-0"));

    /*! Montre cette partie, commencee maintenant. */
    void show(const QString& applicationId, const QString& details,
              const QString& state);
    /*! Discord efface le statut quand le canal se ferme. */
    void clear();

private:
    void send(quint32 opcode, const QJsonObject& payload);

    QLocalSocket m_socket;
    QString m_pipe;
    QString m_applicationId;
    QJsonObject m_activity;
};
