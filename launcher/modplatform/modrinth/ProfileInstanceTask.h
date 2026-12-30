/* AnyMC Launcher — cree une instance Fabric a partir d'une liste de projets
 * Modrinth.
 *
 * Les versions et les dependances sont choisies au moment de creer, puis
 * l'instance est importee comme n'importe quel modpack Modrinth.
 */
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QStringList>

#include "InstanceTask.h"

class ProfileInstanceTask : public InstanceTask
{
    Q_OBJECT
public:
    ProfileInstanceTask(QStringList projects, QString gameVersion);
    ~ProfileInstanceTask() override;

protected:
    void executeTask() override;

private:
    /*! Versions a choisir, par projet : un identifiant de version, ou vide
     *  pour la plus recente. */
    void fetch(const QHash<QString, QString>& wanted);
    void import();

    QStringList m_projects;
    QString m_gameVersion;
    QString m_archive;
    QHash<QString, QString> m_requested;
    QHash<QString, QJsonObject> m_versions;
};
