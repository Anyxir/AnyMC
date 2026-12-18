#pragma once

#include <QWidget>
#include <QString>

#include "anypacks/AnyMCPack.h"

class AnimatedButton;
class QLabel;
class QProgressBar;
class QEnterEvent;
class QPaintEvent;
class QVariantAnimation;

/** Carte de pack de la page Decouvrir (spec 5.3).
 *
 *  Grille verticale : icone, titre, badges MC/loader/type, description sur
 *  2 lignes, meta (taille + SHA courte), etat d installation :
 *   - Installer (primaire)
 *   - Installation en cours : barre + %, bouton desactive
 *   - Installe (vX) : coche, neutre, sans action
 *   - Mettre a jour (primaire)
 *   - Echec (danger) + Reessayer
 *
 *  Les etats transitoires (en cours / echec) vivent dans la carte : l etat
 *  persiste (PackInstallState) ne connait que installe / mise a jour.
 */
class PackCard : public QWidget
{
    Q_OBJECT
public:
    enum class InstallStatus
    {
        NotInstalled,
        Installed,
        UpdateAvailable,
    };

    explicit PackCard(const AnyMCPack& pack, QWidget* parent = nullptr);

    const AnyMCPack& pack() const { return m_pack; }
    QString packId() const { return m_pack.id; }

    void setInstallStatus(InstallStatus status, const QString& installedVersion = QString());
    InstallStatus status() const { return m_status; }

    void setBusy(bool busy);
    bool isBusy() const { return m_busy; }

    void setProgress(qint64 current, qint64 total);
    void setInstallFailed(const QString& reason);
    bool hasFailed() const { return m_failed; }

signals:
    void installRequested(const AnyMCPack& pack);

private:
    void applyState();

    // Survol anime 120 ms (spec 6) : bordure fond de #3a3a3a a #4a4a4a.
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void startHover(bool hovered);

    AnyMCPack m_pack;
    InstallStatus m_status = InstallStatus::NotInstalled;
    bool m_busy = false;
    bool m_failed = false;
    QString m_installedVersion;
    // 0 = repos, 1 = survol complet ; anime par m_hoverAnim.
    qreal m_hoverT = 0.0;
    QVariantAnimation* m_hoverAnim = nullptr;

    QLabel* m_title = nullptr;
    QLabel* m_desc = nullptr;
    QLabel* m_meta = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_progressPct = nullptr;
    QWidget* m_progressRow = nullptr;
    QProgressBar* m_progress = nullptr;
    AnimatedButton* m_install = nullptr;
};
