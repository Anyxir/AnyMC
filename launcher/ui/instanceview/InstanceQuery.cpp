/* AnyMC Launcher — requêtes pures sur la liste des instances. */
#include "InstanceQuery.h"

#include <QCollator>
#include <QLocale>

#include <algorithm>

namespace
{
QCollator naturalCollator()
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setLocale(QLocale::system());
    return collator;
}

bool loaderAccepted(const QString& loader, const QList<QString>& loaders)
{
    if (loaders.isEmpty())
    {
        return true;
    }
    // Miroir de InstanceMeta::loaderNames : sans chargeur = Vanilla, et un
    // instance peut porter plusieurs chargeurs ("Forge + Quilt").
    const QString actual =
        loader.isEmpty() ? QStringLiteral("Vanilla") : loader;
    const QStringList present =
        actual.split(QLatin1String(" + "), Qt::SkipEmptyParts);
    for (const QString& wanted : loaders)
    {
        for (const QString& one : present)
        {
            if (one.compare(wanted, Qt::CaseInsensitive) == 0)
            {
                return true;
            }
        }
    }
    return false;
}
}  // namespace

namespace InstanceQuery
{
SortMode modeFromString(const QString& value)
{
    if (value == QLatin1String("LastLaunch"))
    {
        return SortMode::LastLaunch;
    }
    if (value == QLatin1String("Version"))
    {
        return SortMode::Version;
    }
    if (value == QLatin1String("Size"))
    {
        return SortMode::Size;
    }
    return SortMode::Name;
}

QString modeToString(SortMode mode)
{
    switch (mode)
    {
        case SortMode::LastLaunch:
            return QStringLiteral("LastLaunch");
        case SortMode::Version:
            return QStringLiteral("Version");
        case SortMode::Size:
            return QStringLiteral("Size");
        case SortMode::Name:
            break;
    }
    return QStringLiteral("Name");
}

QList<QString> availableLoaders(const QList<Entry>& entries)
{
    QList<QString> loaders;
    for (const Entry& entry : entries)
    {
        if (entry.loader.isEmpty())
        {
            continue;
        }
        bool known = false;
        for (const QString& already : std::as_const(loaders))
        {
            if (already.compare(entry.loader, Qt::CaseInsensitive) == 0)
            {
                known = true;
                break;
            }
        }
        if (!known)
        {
            loaders.append(entry.loader);
        }
    }
    const QCollator collator = naturalCollator();
    std::sort(loaders.begin(), loaders.end(),
              [&collator](const QString& left, const QString& right) {
                  return collator.compare(left, right) < 0;
              });
    return loaders;
}

bool anyLoaderMatches(const QStringList& instanceLoaders, const QString& wanted)
{
    if (wanted.isEmpty())
    {
        return true;
    }
    for (const QString& loader : instanceLoaders)
    {
        if (loader.compare(wanted, Qt::CaseInsensitive) == 0)
        {
            return true;
        }
    }
    return false;
}
bool matches(const Entry& entry, const QString& searchTerm)
{
    const QString term = searchTerm.trimmed();
    if (term.isEmpty())
    {
        return true;
    }
    return entry.name.contains(term, Qt::CaseInsensitive)
           || entry.group.contains(term, Qt::CaseInsensitive)
           || entry.id.contains(term, Qt::CaseInsensitive);
}

QList<Entry> query(const QList<Entry>& entries, const QString& searchTerm,
                   const QList<QString>& loaders, SortMode mode)
{
    QList<Entry> result;
    result.reserve(entries.size());
    for (const Entry& entry : entries)
    {
        if (matches(entry, searchTerm) && loaderAccepted(entry.loader, loaders))
        {
            result.append(entry);
        }
    }

    const QCollator collator = naturalCollator();
    std::sort(result.begin(), result.end(),
              [&collator, mode](const Entry& left, const Entry& right) {
                  if (left.group != right.group)
                  {
                      const int byGroup =
                          left.group.localeAwareCompare(right.group);
                      if (byGroup != 0)
                      {
                          return byGroup < 0;
                      }
                  }
                  switch (mode)
                  {
                      case SortMode::LastLaunch:
                          if (left.lastLaunch != right.lastLaunch)
                          {
                              return left.lastLaunch > right.lastLaunch;
                          }
                          break;
                      case SortMode::Version:
                          if (left.version != right.version)
                          {
                              const int byVersion =
                                  collator.compare(left.version, right.version);
                              if (byVersion != 0)
                              {
                                  return byVersion < 0;
                              }
                          }
                          break;
                      case SortMode::Size:
                          // -1 = taille inconnue : classée en dernier.
                          if (left.size != right.size)
                          {
                              return left.size > right.size;
                          }
                          break;
                      case SortMode::Name:
                          break;
                  }
                  // Egalite (ou tri par nom) : repli sur l ordre naturel.
                  return collator.compare(left.name, right.name) < 0;
              });
    return result;
}
}  // namespace InstanceQuery
