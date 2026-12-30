# AnyMC : interface dorée en verre (étape 1)

Validée le 2026-12-29 sur la maquette cliquable `work/maquette-or/index.html`.

## But
Une UX calquée sur Modrinth App et une UI moderne, sobre, dorée, en verre (Liquid Glass). AnyMC Packs disparaît.

## Approches
1. **Retenue : Qt Widgets, verre peint** (décor flouté en cache, reflet, liseré clair). Tout le lanceur existant reste utilisable. Limite : pas de réfraction réelle.
2. Réécriture QML avec shaders : vraie réfraction, mais toutes les pages à refaire.
3. Interface web embarquée : +150 Mo et une seconde pile à maintenir.

## Écrans
- **Menu** : rail de verre flottant de 76 px. Jouer, Découvrir ; en bas tâches, Réglages, compte. Skins s'ajoutera à l'étape 3, quand il fonctionnera.
- **Jouer** : « Reprendre » (dernières instances ; mondes et serveurs à l'étape 2), « Mes instances » (recherche, tri, filtre, cartes horizontales), dock de verre (instance choisie, Gérer, Jouer).
- **Instance**, dans la fenêtre : retour, icône, titre, actions, Jouer, onglets de verre Contenu / Mondes et serveurs / Captures / Journaux / Réglages.
- **Découvrir** : « Ajouter à », onglets Mods / Modpacks / Packs de ressources / Shaders, recherche Modrinth, bouton Installer par ligne, dépendances comprises.

## Règles
- Or `#dcb75f`, or clair `#f0d58e`, encre `#1c1507`, texte `#f6f1e7` / `#c9c0b0` / `#a1978a`, fond `#0e0c0b`, surface de contenu `rgba(25,21,17,.9)`.
- Verre seulement sur la navigation et les commandes ; jamais sur les listes, jamais verre sur verre.
- Contraste ≥ 4,5:1 ; animations coupées si Windows les coupe.
- Toute fonction de l'ancienne barre d'état reste accessible.

## Hors périmètre
Mondes et serveurs dans Reprendre, skins, mods intégrés, export .mrpack, sauvegardes, Discord : étapes 2 à 6.
