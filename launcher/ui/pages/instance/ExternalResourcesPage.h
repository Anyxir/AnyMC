#pragma once

#include <QIcon>
#include <QMainWindow>
#include <QModelIndex>
#include <QPoint>
#include <QSortFilterProxyModel>
#include <QString>

#include <memory>

#include "BaseInstance.h"
#include "modplatform/modrinth/ModrinthFiles.h"
#include "ui/pages/BasePage.h"

class EmptyState;
class LogoCache;
class PageHeader;
class ResourceFolderModel;

namespace Ui
{
class ExternalResourcesPage;
}

/* This page is used as a base for pages in which the user can manage external
 * resources related to the game, such as mods, shaders or resource packs. */
class ExternalResourcesPage : public QMainWindow, public BasePage
{
    Q_OBJECT

public:
    explicit ExternalResourcesPage(BaseInstance* instance,
                                   std::shared_ptr<ResourceFolderModel> model,
                                   QWidget* parent = nullptr);
    virtual ~ExternalResourcesPage();

    virtual QString displayName() const override = 0;
    virtual QIcon icon() const override = 0;
    virtual QString id() const override = 0;
    virtual QString helpPage() const override = 0;

    virtual bool shouldDisplay() const override = 0;

    void openedImpl() override;
    void closedImpl() override;

    void retranslate() override;

    void setFilter(const QString& filter)
    {
        m_fileSelectionFilter = filter;
    }

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;
    bool listFilter(QKeyEvent* ev);
    QMenu* createPopupMenu() override;

    /*! type : onglet de Decouvrir qui propose ce contenu, ou -1. L'ancien
     *  dialogue (CurseForge et autres sources) reste dans le menu. */
    void setupDownloadAction(const QString& tooltip, int type = -1);
    bool confirmRemoval();

protected slots:
    void itemActivated(const QModelIndex& index);
    void filterTextChanged(const QString& newContents);
    virtual void runningStateChanged(bool running);

    virtual void addItem();
    virtual void removeItem();

    virtual void enableItem();
    virtual void disableItem();

    virtual void viewFolder();
    virtual void viewConfigs();

    void ShowContextMenu(const QPoint& pos);

private:
    void updateEmptyState();
    /*! Demande a Modrinth l'icone et la description de ce qui n'en a pas. */
    void identify();
    void openProject();

protected:
    BaseInstance* m_instance = nullptr;

    Ui::ExternalResourcesPage* ui = nullptr;
    std::shared_ptr<ResourceFolderModel> m_model;
    QSortFilterProxyModel* m_filterModel = nullptr;

    QString m_fileSelectionFilter;
    QString m_viewFilter;

    bool m_controlsEnabled = true;
    PageHeader* m_header = nullptr;

private:
    friend class ContentDelegate;

    EmptyState* m_empty = nullptr;
    LogoCache* m_logos = nullptr;
    ModrinthFiles::Projects m_projects;
    int m_discoverType = -1;
};
