/* AnyMC Launcher — boutons « Réinitialiser » par groupe (spec 5.5). */
#include "SettingsGroupReset.h"

#include "Application.h"
#include "settings/SettingsObject.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QSpacerItem>
#include <QWidget>

namespace SettingsGroupReset
{
void attach(QWidget* page, const QList<GroupKeys>& groups,
            std::function<void()> reload)
{
    if (!page)
        return;
    auto s = APPLICATION->settings();
    for (const auto& group : groups)
    {
        auto* container = page->findChild<QWidget*>(group.first);
        if (!container || !container->layout())
            continue;

        auto* row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->addStretch(1);
        auto* button = new QPushButton(QObject::tr("Réinitialiser"), container);
        button->setObjectName(QStringLiteral("groupResetButton"));
        button->setCursor(Qt::PointingHandCursor);
        row->addWidget(button);
        auto* layout = container->layout();
        if (auto* box = qobject_cast<QBoxLayout*>(layout))
        {
            // Avant un spacer final (onglets), sinon le bouton tombe hors vue.
            int index = box->count();
            if (index > 0 && dynamic_cast<QSpacerItem*>(box->itemAt(index - 1)))
                --index;
            box->insertLayout(index, row);
        }
        else if (auto* grid = qobject_cast<QGridLayout*>(layout))
        {
            grid->addItem(row, grid->rowCount(), 0, 1,
                          qMax(1, grid->columnCount()));
        }
        else if (auto* form = qobject_cast<QFormLayout*>(layout))
        {
            form->addRow(row);
        }
        else
        {
            delete row;
            continue;
        }
        const QStringList keys = group.second;

        QObject::connect(button, &QPushButton::clicked, page, [s, keys, reload] {
            for (const auto& key : keys)
            {
                if (s->contains(key))
                    s->reset(key);
            }
            if (reload)
                reload();
        });
    }
}
}  // namespace SettingsGroupReset
