/* AnyMC Launcher — carte d'un paquet du catalogue AnyMC Packs.
 *
 * Affiche les informations publiees et propose l'installation. Aucune donnee
 * n'est inventee : tout vient du catalogue.
 */
#pragma once

#include <QWidget>

#include "anypacks/AnyMCPack.h"

class QLabel;
class QPushButton;

class PackCard : public QWidget
{
    Q_OBJECT
public:
    explicit PackCard(const AnyMCPack& pack, QWidget* parent = nullptr);

    AnyMCPack pack() const
    {
        return m_pack;
    }

    void setBusy(bool busy);

signals:
    void installRequested(const AnyMCPack& pack);

private:
    AnyMCPack m_pack;
    QLabel* m_title = nullptr;
    QLabel* m_subtitle = nullptr;
    QLabel* m_details = nullptr;
    QPushButton* m_install = nullptr;
};