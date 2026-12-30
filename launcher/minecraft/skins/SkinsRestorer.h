/* AnyMC Launcher — skins des comptes hors ligne, au format du mod
 * SkinsRestorer.
 *
 * Un « dossier SkinsRestorer » contient skins/ (textures signees) et players/
 * (le choix de chaque joueur). C'est celui du mod, config/skinsrestorer dans
 * une instance, ou celui du lanceur, organise pareil.
 */
#pragma once

#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace SkinsRestorer
{
struct Skin
{
    /*! « CUSTOM » (nom libre) ou « PLAYER » (uuid d'un joueur). */
    QString type;
    QString identifier;
    /*! Contenu du fichier du mod, recopie tel quel. */
    QJsonObject data;

    bool isValid() const
    {
        return !identifier.isEmpty();
    }
    bool operator==(const Skin& other) const
    {
        return type == other.type && identifier == other.identifier;
    }
    QString label() const;
    /*! Adresse https de la texture chez Mojang, vide si elle est ailleurs. */
    QString textureUrl() const;
    bool isSlim() const;
};

/*! Nom de fichier sur, prefixe pour ne pas ecraser les skins du mod. */
QString identifierFor(const QString& name);

Skin customSkin(const QString& identifier, const QString& value,
                const QString& signature);

QString folderIn(const QString& gameRoot);
bool isInstalled(const QString& modsRoot);

QList<Skin> readSkins(const QString& folder);
/*! Skin choisi par ce joueur ; seuls type et identifier sont remplis. */
Skin currentSkin(const QString& folder, const QString& uuid);

bool saveSkin(const QString& folder, const Skin& skin);
/*! Enregistre le skin et le donne au joueur, sans toucher a ses favoris. */
bool applySkin(const QString& folder, const QString& uuid, const Skin& skin);

/*! De face, 16 x 32 pixels. */
QImage renderFront(const QImage& texture, bool slim);
}  // namespace SkinsRestorer
