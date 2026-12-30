/* AnyMC Launcher — page Skins : choisir son skin avec un compte hors ligne.
 *
 * Le skin est ecrit pour le mod SkinsRestorer dans chaque instance qui l'a.
 */
#pragma once

#include <QWidget>

#include <functional>

#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/skins/SkinsRestorer.h"

class LogoCache;
class MinecraftInstance;
class QLabel;
class QListWidget;
class QNetworkReply;
class QPushButton;

class SkinsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SkinsPage(QWidget* parent = nullptr);

    /*! Skins ajoutes depuis le lanceur, et dernier choix. */
    static QString library();

signals:
    void applied(const QString& message);
    void failed(const QString& message);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void reload();
    void updateIcons();
    void updatePreview();
    void apply();
    void addFromPlayer();
    void addFromFile();
    /*! Attend la reponse JSON ; done n'est appele qu'en cas de succes. */
    void readReply(QNetworkReply* reply, const QString& notFound,
                   std::function<void(const QJsonObject&)> done);
    void add(const SkinsRestorer::Skin& skin);
    QList<MinecraftInstance*> targets() const;

    LogoCache* m_textures;
    QList<SkinsRestorer::Skin> m_skins;
    SkinsRestorer::Skin m_current;
    MinecraftAccountPtr m_account;
    QLabel* m_subtitle;
    QLabel* m_preview;
    QLabel* m_name;
    QLabel* m_status;
    QListWidget* m_list;
    QPushButton* m_apply;
    QPushButton* m_fromPlayer;
    QPushButton* m_fromFile;
};
