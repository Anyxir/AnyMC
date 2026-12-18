/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "InstanceProxyModel.h"

#include "InstanceList.h"
#include "InstanceView.h"
#include "InstanceMeta.h"
#include "InstanceQuery.h"
#include "Application.h"
#include "BaseInstance.h"
#include <icons/IconList.h>

#include <QLocale>
#include <QVariant>

InstanceProxyModel::InstanceProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent)
{
    m_naturalSort.setNumericMode(true);
    m_naturalSort.setCaseSensitivity(Qt::CaseSensitivity::CaseInsensitive);
    // FIXME: use loaded translation as source of locale instead, hook this up
    // to translation changes
    m_naturalSort.setLocale(QLocale::system());
    setDynamicSortFilter(true);
}

void InstanceProxyModel::setSearchTerm(const QString& term)
{
    QString trimmed = term.trimmed();
    if (trimmed == searchTerm)
    {
        return;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    searchTerm = trimmed;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    searchTerm = trimmed;
    invalidateFilter();
#endif
}

void InstanceProxyModel::setLoaderFilter(const QString& loader)
{
    QString trimmed = loader.trimmed();
    if (trimmed == loaderFilter)
    {
        return;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    loaderFilter = trimmed;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    loaderFilter = trimmed;
    invalidateFilter();
#endif
}

void InstanceProxyModel::setSizes(const QHash<QString, qint64>& sizes)
{
    if (sizes == m_sizes)
    {
        return;
    }
    m_sizes = sizes;
    // invalidate() reordonne aussi : le tri Taille depend de ces valeurs.
    invalidate();
}

QVariant InstanceProxyModel::data(const QModelIndex& index, int role) const
{
    QVariant data = QSortFilterProxyModel::data(index, role);
    if (role == Qt::DecorationRole)
    {
        return QVariant(APPLICATION->icons()->getIcon(data.toString()));
    }
    return data;
}

bool InstanceProxyModel::lessThan(const QModelIndex& left,
                                  const QModelIndex& right) const
{
    const QString leftCategory =
        left.data(InstanceViewRoles::GroupRole).toString();
    const QString rightCategory =
        right.data(InstanceViewRoles::GroupRole).toString();
    if (leftCategory == rightCategory)
    {
        return subSortLessThan(left, right);
    }
    else
    {
        // FIXME: real group sorting happens in
        // InstanceView::updateGeometries(), see LocaleString
        auto result = leftCategory.localeAwareCompare(rightCategory);
        if (result == 0)
        {
            return subSortLessThan(left, right);
        }
        return result < 0;
    }
}

bool InstanceProxyModel::subSortLessThan(const QModelIndex& left,
                                         const QModelIndex& right) const
{
    BaseInstance* pdataLeft =
        static_cast<BaseInstance*>(left.internalPointer());
    BaseInstance* pdataRight =
        static_cast<BaseInstance*>(right.internalPointer());
    // Reglage InstSortMode partage avec la page Launcher (spec 5.2) :
    // Nom | Version MC | Dernier lancement | Taille.
    const auto mode = InstanceQuery::modeFromString(
        APPLICATION->settings()->get("InstSortMode").toString());
    switch (mode)
    {
        case InstanceQuery::SortMode::LastLaunch:
            if (pdataLeft->lastLaunch() != pdataRight->lastLaunch())
            {
                return pdataLeft->lastLaunch() > pdataRight->lastLaunch();
            }
            break;
        case InstanceQuery::SortMode::Version:
        {
            const QString versionLeft = InstanceMeta::versionLabel(pdataLeft);
            const QString versionRight = InstanceMeta::versionLabel(pdataRight);
            if (versionLeft != versionRight)
            {
                return m_naturalSort.compare(versionLeft, versionRight) < 0;
            }
            break;
        }
        case InstanceQuery::SortMode::Size:
        {
            // Taille inconnue (-1) : classee en derniere position.
            const qint64 sizeLeft = m_sizes.value(pdataLeft->id(), -1);
            const qint64 sizeRight = m_sizes.value(pdataRight->id(), -1);
            if (sizeLeft != sizeRight)
            {
                return sizeLeft > sizeRight;
            }
            break;
        }
        case InstanceQuery::SortMode::Name:
            break;
    }
    return m_naturalSort.compare(pdataLeft->name(), pdataRight->name()) < 0;
}

bool InstanceProxyModel::filterAcceptsRow(int sourceRow,
                                          const QModelIndex& sourceParent) const
{
    QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);

    InstanceQuery::Entry entry;
    entry.id = index.data(InstanceList::InstanceIDRole).toString();
    entry.name = index.data().toString();
    entry.group = index.data(InstanceList::GroupRole).toString();
    if (!InstanceQuery::matches(entry, searchTerm))
    {
        return false;
    }

    if (!loaderFilter.isEmpty())
    {
        auto instance =
            static_cast<BaseInstance*>(index.internalPointer());
        if (!instance ||
            !InstanceQuery::anyLoaderMatches(InstanceMeta::loaderNames(instance),
                                            loaderFilter))
        {
            return false;
        }
    }
    return true;
}

#include "moc_InstanceProxyModel.cpp"
