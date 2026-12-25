/* AnyMC Launcher — permanent navigation sidebar.
 *
 * Thin widget over a QListWidget so every visual property stays under QSS
 * control (object names are set once here and used by the dark theme).
 */
#pragma once

#include <QWidget>

class QLabel;
class QVBoxLayout;
class QAbstractButton;

class AnyMCSidebar : public QWidget
{
    Q_OBJECT
public:
    explicit AnyMCSidebar(QWidget* parent = nullptr);

    enum Section {
        Home,
        Instances,
        Discover,
        Accounts,
        Settings
    };

    void setCurrentSection(Section section);

    /*! Branche l indicateur de taches (popover des tasks en cours). */
    void setTaskModel(class TaskFeedbackModel* model);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void sectionSelected(AnyMCSidebar::Section section);

private:
    void addEntry(Section section, const char* text, const QString& iconName);

    /*! Deploie la pastille de selection sur la section courante. */
    void updateIndicator(bool animate);

    QVBoxLayout* m_entries = nullptr;
    QLabel* m_logo = nullptr;
    QLabel* m_version = nullptr;
    QList<QAbstractButton*> m_buttons;
    QWidget* m_indicator = nullptr;
    Section m_current = Home;
};