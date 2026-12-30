# Interface dorée, plan (exécution directe)

Conception : `docs/superpowers/specs/2026-12-29-interface-doree-design.md`

1. **Retrait d'AnyMC Packs.** Supprimer `launcher/anypacks/` sauf `OptionsSync*`, `PackCard`, `anymc_packcard.qss`, leurs tests et leurs références. Vérif : compilation, `git grep` vide.
2. **Thème.** Jetons verts vers or dans QSS, palette, SVG, PlayCard. `ui/widgets/Glass.{h,cpp}` : `GlassBackdrop` (décor et sa version floutée, en cache) et `GlassPanel` (verre).
3. **Coquille.** `AnyMCSidebar` en rail ; sections `Home, Discover, Accounts, Settings` ; barre d'état remplacée par un menu « Plus » ; Accueil et Instances fusionnés ; `PlayCard` en dock ; cartes horizontales.
4. **Instance.** `InstanceWindow` hébergée dans `sectionStack`, fenêtre séparée seulement si la fenêtre principale n'existe pas (`AnyMC.exe -l`). `PageContainer::setPageFilter(QStringList)` pour les onglets. Fermer ou quitter la page enregistre comme avant.
5. **Découvrir.** `ui/pages/DiscoverPage` : recherche Modrinth, installation avec `ResolveDependenciesTask` et `ModDownloadTask`.
6. **Vérif.** ctest (référence : seuls `Library` et `ResourceFolderModel` échouaient), captures de chaque écran à 800x600 et 1280x800, profil vide, partie en cours, réseau coupé.

Cas à surveiller : fermeture de la fenêtre avec une page d'instance non enregistrée ; instance supprimée pendant que sa page est ouverte ; mod sans version compatible ; instance sans chargeur ; réponse de recherche arrivée après une nouvelle frappe.
