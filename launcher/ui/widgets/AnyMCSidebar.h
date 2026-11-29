/* AnyMC Launcher — permanent navigation sidebar.
 *
 * Thin widget over a QListWidget so every visual property stays under QSS
 * control (object names are set once here and used by the dark theme).
 */
#pragma once

#include <QListWidget>
#include <QWidget>

class QLabel;

class AnyMCSidebar : public QWidget
{
    Q_OBJECT
public:
    explicit AnyMCSidebar(QWidget* parent = nullptr);

    enum Section {
        Home,
        Instances,
        Discover,
        Downloads,
        Accounts,
        Settings
    };

    void setCurrentSection(Section section);

signals:
    void sectionSelected(AnyMCSidebar::Section section);

private:
    void addEntry(Section section, const char* text, const QString& iconName);

    QListWidget* m_list = nullptr;
    QLabel* m_logo = nullptr;
    QLabel* m_version = nullptr;
};