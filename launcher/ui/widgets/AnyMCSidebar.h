/* AnyMC Launcher — rail de navigation en verre. */
#pragma once

#include <QList>

#include "ui/widgets/Glass.h"

class QAbstractButton;
class QVBoxLayout;

class AnyMCSidebar : public GlassPanel
{
    Q_OBJECT
public:
    explicit AnyMCSidebar(QWidget* parent = nullptr);

    // Meme ordre que les pages de sectionStack. Accounts n'a pas de bouton :
    // on y arrive par le menu de l'avatar.
    enum Section {
        Home,
        Discover,
        Skins,
        Accounts,
        Settings
    };

    void setCurrentSection(Section section);

    /*! Branche l indicateur de taches (popover des tasks en cours). */
    void setTaskModel(class TaskFeedbackModel* model);

    /*! Pose le bouton du compte tout en bas du rail. */
    void setAccountButton(QWidget* button);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void sectionSelected(AnyMCSidebar::Section section);

private:
    void addEntry(Section section, const QString& text, const QString& iconName);

    /*! Glisse la pastille de selection sous la section courante. */
    void updateIndicator(bool animate);

    QVBoxLayout* m_layout = nullptr;
    QList<QAbstractButton*> m_buttons;
    QWidget* m_indicator = nullptr;
    Section m_current = Home;
};
