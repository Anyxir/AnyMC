/* AnyMC Launcher — page de synchronisation des parametres Minecraft.
 *
 * Montre l'etat de la synchronisation, l'historique des sauvegardes et permet
 * de restaurer une version anterieure. Aucune action n'est silencieuse.
 */
#pragma once

#include <QList>
#include <QMainWindow>
#include <QString>

#include "ui/pages/BasePage.h"

class QListWidget;
class QLabel;
class QPushButton;

class OptionsSyncPage : public QMainWindow, public BasePage
{
    Q_OBJECT

public:
    explicit OptionsSyncPage(QWidget* parent = nullptr);

    QString id() const override
    {
        return "anymc-options";
    }
    QString displayName() const override;
    QIcon icon() const override;
    QString helpPage() const override;

    void retranslate() override;

private:
    void refresh();
    void syncNow();
    void restoreSelected();

    QListWidget* m_history = nullptr;
    QLabel* m_status = nullptr;
    QPushButton* m_sync = nullptr;
    QPushButton* m_restore = nullptr;
    QList<QString> m_historyFiles;
};