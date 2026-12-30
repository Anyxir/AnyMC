#include "PackReferences.h"

#include <QDebug>
#include <QFile>

#include "Exception.h"
#include "FileSystem.h"

namespace
{
/*! Comme Gson ecrit les chaines dans options.txt. */
QString inGson(QString name)
{
    return name.replace('\'', "\\u0027")
        .replace('&', "\\u0026")
        .replace('=', "\\u003d");
}

/*! Comme java.util.Properties ecrit une valeur. */
QString inProperties(const QString& name)
{
    QString value;
    for (const QChar c : name)
    {
        if (c.unicode() > 0x7e)
        {
            value += QStringLiteral("\\u%1")
                         .arg(uint(c.unicode()), 4, 16, QLatin1Char('0'))
                         .toUpper()
                         .replace("\\U", "\\u");
        }
        else if (QStringLiteral(":=#!").contains(c) ||
                 (value.isEmpty() && c == ' '))
        {
            value += QLatin1Char('\\') + c;
        }
        else
        {
            value += c;
        }
    }
    return value;
}

void replaceIn(const QString& path, const QString& before,
               const QString& after)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        return;
    }
    const QByteArray old = file.readAll();
    file.close();
    QByteArray text = old;
    text.replace(before.toUtf8(), after.toUtf8());
    if (text != old)
    {
        try
        {
            FS::write(path, text);
        }
        catch (const Exception& error)
        {
            qWarning() << "Pack reference not updated:" << error.cause();
        }
    }
}
}  // namespace

void renamePackReferences(const QString& gameRoot, const QString& oldName,
                          const QString& newName)
{
    replaceIn(FS::PathCombine(gameRoot, "options.txt"),
              "\"file/" + inGson(oldName) + '"',
              "\"file/" + inGson(newName) + '"');
    for (const auto* settings : { "config/iris.properties",
                                  "optionsshaders.txt" })
    {
        const QString path = FS::PathCombine(gameRoot, settings);
        for (const auto* end : { "\r\n", "\n" })
        {
            replaceIn(path, "shaderPack=" + inProperties(oldName) + end,
                      "shaderPack=" + inProperties(newName) + end);
        }
    }
    const QString shaders = FS::PathCombine(gameRoot, "shaderpacks");
    // Ne remplace jamais des options deja faites pour le nouveau.
    QFile::copy(FS::PathCombine(shaders, oldName + ".txt"),
                FS::PathCombine(shaders, newName + ".txt"));
}
