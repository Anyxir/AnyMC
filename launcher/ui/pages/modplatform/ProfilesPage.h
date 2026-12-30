/* AnyMC Launcher — profils guides : une instance prete a jouer selon l'envie.
 *
 * Seules les versions de Minecraft ou tous les mods du profil existent sont
 * proposees.
 */
#pragma once

#include <QHash>
#include <QStringList>
#include <QWidget>

#include "Application.h"
#include "ui/pages/BasePage.h"

class NewInstanceDialog;
class QComboBox;
class QLabel;
class QListWidget;

class ProfilesPage : public QWidget, public BasePage
{
    Q_OBJECT

public:
    explicit ProfilesPage(NewInstanceDialog* dialog, QWidget* parent = nullptr);

    QString displayName() const override
    {
        return tr("Profils guidés");
    }
    QIcon icon() const override
    {
        return APPLICATION->getThemedIcon("sparkles");
    }
    QString id() const override
    {
        return "profiles";
    }

    void openedImpl() override;

private:
    void profileChanged();
    void showVersions(const QStringList& versions);
    void suggest();

    NewInstanceDialog* m_dialog;
    QListWidget* m_list;
    QComboBox* m_version;
    QLabel* m_status;
    // Versions possibles de chaque profil, deja demandees a Modrinth.
    QHash<int, QStringList> m_versions;
};
