/* AnyMC Launcher — page Découvrir : chercher et installer depuis Modrinth.
 *
 * Tout part de l'instance choisie (« Ajouter à ») : la recherche ne montre que
 * ce qui est compatible, et un clic installe avec les dépendances.
 */
#pragma once

#include "BaseInstance.h"
#include "modplatform/ModIndex.h"
#include "modplatform/modrinth/ModrinthAPI.h"

#include <QHash>
#include <QSet>
#include <QWidget>

#include <memory>

class EmptyState;
class GlassTabs;
class InstanceTask;
class LogoCache;
class MinecraftInstance;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QTimer;
class ResourceFolderModel;
class Task;

class DiscoverPage : public QWidget
{
    Q_OBJECT
public:
    explicit DiscoverPage(QWidget* parent = nullptr);

    /*! Prepare la page pour completer cette instance. */
    void openFor(const InstancePtr& instance, ModAPI::ResourceType type);

signals:
    void taskRequested(Task* task, const QString& title);
    void modpackRequested(const QString& name, const QString& iconFile,
                          InstanceTask* task);
    void failed(const QString& message);

protected:
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    enum Tab
    {
        Mods,
        Modpacks,
        ResourcePacks,
        Shaders,
        Essentials
    };

    void refillInstances();
    void instanceChanged();
    void updateControls();
    void search();
    void fetchPage();
    void showResults(const QByteArray& response);
    void showState(const QString& icon, const QString& title,
                   const QString& subtitle);
    void install(QListWidgetItem* item);
    void installProject(const ModPlatform::IndexedPack& pack);
    void installModpack(const ModPlatform::IndexedPack& pack);
    void download(const QList<QPair<ModPlatform::IndexedPack,
                                    ModPlatform::IndexedVersion>>& files,
                  const InstancePtr& instance,
                  const std::shared_ptr<ResourceFolderModel>& folder,
                  bool indexed, const QString& key);
    void installFailed(const QString& key, const QString& message);

    MinecraftInstance* minecraft() const;
    ModAPI::ResourceType resourceType() const;
    std::shared_ptr<ResourceFolderModel> folder() const;
    QString stateKey(const ModPlatform::IndexedPack& pack) const;
    void refreshStates();
    /*! Retrouve ce que l'instance contient deja. */
    void findInstalled();

    ModrinthAPI m_api;
    InstancePtr m_instance;
    GlassTabs* m_tabs;
    QLabel* m_targetLabel;
    QComboBox* m_target;
    QComboBox* m_sort;
    QLineEdit* m_search;
    QListWidget* m_list;
    EmptyState* m_state;
    LogoCache* m_logos;
    QTimer* m_typing;

    NetJob::Ptr m_job;
    QHash<QString, NetJob::Ptr> m_versionJobs;
    // Une réponse d'une recherche précédente ne doit jamais s'afficher.
    int m_generation = 0;
    bool m_loading = false;
    bool m_exhausted = false;

    QSet<QString> m_installing;
    QSet<QString> m_installed;
};
