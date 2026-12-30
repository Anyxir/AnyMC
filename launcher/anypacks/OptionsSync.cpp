#include "OptionsSync.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStringList>

namespace AnyMC
{

QVector<OptionEntry> readOptions(const QString& path, bool& ok, int& version)
{
    QVector<OptionEntry> entries;
    version = 0;
    ok = false;

    QFile file(path);
    if (!file.open(QFile::ReadOnly | QFile::Text))
    {
        return entries;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd())
    {
        QString line = in.readLine();
        if (line.endsWith('\r'))
        {
            line.chop(1);
        }
        const int separator = line.indexOf(':');
        if (separator <= 0)
        {
            continue;
        }
        const QString key = line.left(separator);
        const QString value = line.mid(separator + 1);
        if (key == "version")
        {
            version = value.toInt();
            continue;
        }
        entries.append({key, value});
    }
    ok = true;
    return entries;
}

bool writeOptions(const QString& path, const QVector<OptionEntry>& entries, int version)
{
    QSaveFile out(path);
    if (!out.open(QFile::WriteOnly | QFile::Text))
    {
        return false;
    }
    QTextStream stream(&out);
    stream.setEncoding(QStringConverter::Utf8);
    if (version != 0)
    {
        stream << "version:" << version << '\n';
    }
    for (const auto& entry : entries)
    {
        stream << entry.key << ':' << entry.value << '\n';
    }
    return out.commit();
}

QStringList conflictingKeys(const QVector<OptionEntry>& current, const QVector<OptionEntry>& reference)
{
    QStringList conflicts;
    QHash<QString, QString> referenceValues;
    for (const auto& entry : reference)
    {
        referenceValues.insert(entry.key, entry.value);
    }
    for (const auto& entry : current)
    {
        const auto it = referenceValues.constFind(entry.key);
        if (it != referenceValues.constEnd() && it.value() != entry.value)
        {
            conflicts.append(entry.key);
        }
    }
    return conflicts;
}

QVector<OptionEntry> mergeOptions(const QVector<OptionEntry>& current, const QVector<OptionEntry>& reference)
{
    // Les valeurs du jeu en cours gagnent ; les clefs absentes sont ajoutees.
    QVector<OptionEntry> merged = current;
    QSet<QString> present;
    for (const auto& entry : current)
    {
        present.insert(entry.key);
    }
    for (const auto& entry : reference)
    {
        if (!present.contains(entry.key))
        {
            merged.append(entry);
            present.insert(entry.key);
        }
    }
    return merged;
}

QString historyEntryPath(const QString& historyDir, const QDateTime& when)
{
    return QDir(historyDir).absoluteFilePath(when.toString("yyyy-MM-dd_HH-mm-ss") + ".txt");
}

}  // namespace AnyMC