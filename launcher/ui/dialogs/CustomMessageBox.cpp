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

#include "CustomMessageBox.h"

#include <QAbstractButton>
#include <QBoxLayout>
#include <QDialogButtonBox>

namespace CustomMessageBox
{
QMessageBox* selectable(QWidget* parent, const QString& title,
                        const QString& text, QMessageBox::Icon icon,
                        QMessageBox::StandardButtons buttons,
                        QMessageBox::StandardButton defaultButton)
{
    QMessageBox* messageBox = new QMessageBox(parent);
    messageBox->setWindowTitle(title);
    messageBox->setText(text);
    messageBox->setStandardButtons(buttons);
    messageBox->setDefaultButton(defaultButton);
    messageBox->setTextInteractionFlags(Qt::TextSelectableByMouse);
    messageBox->setIcon(icon);
    messageBox->setTextInteractionFlags(Qt::TextBrowserInteraction);
    QObject::connect(messageBox, &QDialog::finished, messageBox,
                     &QObject::deleteLater);

    return messageBox;
}

QMessageBox* destructive(QWidget* parent, const QString& title,
                         const QString& text, const QString& confirmLabel)
{
    auto* messageBox = new QMessageBox(parent);
    messageBox->setWindowTitle(title);
    messageBox->setText(text);
    messageBox->setIcon(QMessageBox::Warning);
    messageBox->setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    // Confirmation explicite (spec 5.8) : le safe est par defaut — Entree
    // comme Echap annulent la destruction.
    messageBox->setDefaultButton(QMessageBox::No);

    auto* confirm = messageBox->button(QMessageBox::Yes);
    confirm->setText(confirmLabel);
    confirm->setProperty("variant", "danger");

    // Danger a gauche (spec 5.8) : retire du groupe de droite du
    // QDialogButtonBox et re-insere avant l etirement interne, d ou le
    // bouton danger seul en bas a gauche.
    if (auto* box = messageBox->findChild<QDialogButtonBox*>())
    {
        box->removeButton(confirm);
        if (auto* layout = qobject_cast<QBoxLayout*>(box->layout()))
        {
            layout->insertWidget(0, confirm);
        }
    }

    QObject::connect(messageBox, &QDialog::finished, messageBox,
                     &QObject::deleteLater);

    return messageBox;
}
}  // namespace CustomMessageBox
