/* AnyMC Launcher — le choix d'un skin ne perd rien de ce que le mod garde. */
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

#include "minecraft/skins/SkinsRestorer.h"

class SkinsRestorerTest : public QObject
{
    Q_OBJECT

    // Fictif.
    const QString m_uuid = "0123456789ab3cde8f0123456789abcd";

    static QJsonObject read(const QString& path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly)
                   ? QJsonDocument::fromJson(file.readAll()).object()
                   : QJsonObject();
    }

    static SkinsRestorer::Skin skin(const QString& name)
    {
        const QByteArray value =
            R"({"textures":{"SKIN":{"url":"http://textures.minecraft.net/texture/ab","metadata":{"model":"slim"}}}})";
        return SkinsRestorer::customSkin(SkinsRestorer::identifierFor(name),
                                         value.toBase64(), "sig");
    }

private slots:
    void test_identifier()
    {
        QCOMPARE(SkinsRestorer::identifierFor("../Mon Skin.x"),
                 QString("anymc-mon-skin-x"));
        QCOMPARE(SkinsRestorer::identifierFor("///"), QString("anymc-skin"));
    }

    void test_applyThenRead()
    {
        QTemporaryDir dir;
        QVERIFY(SkinsRestorer::applySkin(dir.path(), m_uuid, skin("Notch")));
        const auto skins = SkinsRestorer::readSkins(dir.path());
        QCOMPARE(skins.size(), 1);
        QVERIFY(skins.first().isSlim());
        QCOMPARE(skins.first().textureUrl(),
                 QString("https://textures.minecraft.net/texture/ab"));
        QVERIFY(SkinsRestorer::currentSkin(dir.path(), m_uuid) ==
                skins.first());
    }

    void test_keepsPlayerData()
    {
        QTemporaryDir dir;
        QVERIFY(SkinsRestorer::applySkin(dir.path(), m_uuid, skin("a")));
        const QString path =
            dir.filePath("players/01234567-89ab-3cde-8f01-23456789abcd.player");
        auto player = read(path);
        player["dataVersion"] = 2;
        player["favourites"] = QJsonArray{ 1 };
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(player).toJson());
        file.close();

        QVERIFY(SkinsRestorer::applySkin(dir.path(), m_uuid, skin("b")));
        player = read(path);
        QCOMPARE(player["dataVersion"].toInt(), 2);
        QCOMPARE(player["favourites"].toArray().size(), 1);
        QCOMPARE(player["history"].toArray().size(), 2);
        QCOMPARE(player["skinIdentifier"].toObject()["identifier"].toString(),
                 QString("anymc-b"));

        // Illisible : on n'ecrase pas.
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{casse");
        file.close();
        QVERIFY(!SkinsRestorer::applySkin(dir.path(), m_uuid, skin("c")));
    }

    void test_render()
    {
        QImage texture(64, 64, QImage::Format_ARGB32);
        texture.fill(Qt::transparent);
        texture.setPixelColor(8, 8, Qt::red);
        texture.setPixelColor(36, 52, Qt::blue);
        const QImage front = SkinsRestorer::renderFront(texture, false);
        QCOMPARE(front.size(), QSize(16, 32));
        QCOMPARE(front.pixelColor(4, 0), QColor(Qt::red));
        QCOMPARE(front.pixelColor(12, 8), QColor(Qt::blue));
        QVERIFY(SkinsRestorer::renderFront(QImage(128, 128,
                                                  QImage::Format_ARGB32),
                                           false)
                    .isNull());
    }
};

QTEST_GUILESS_MAIN(SkinsRestorerTest)

#include "SkinsRestorer_test.moc"
