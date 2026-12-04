# Repository Guidelines

## Projet et structure

Ce projet ajoute une boîte de dialogue d’alimentation à KDE Plasma 6 sous Wayland. **Alt+F4** l’ouvre après **Meta+D** ou sur un bureau vide. Quand une application a le focus, le raccourci demande sa fermeture normale. La fenêtre suit le thème de Plasma, affiche les actions disponibles pour la session et respecte les réglages de confirmation du système.

- `src/main.cpp` expose la fenêtre sur D-Bus. `rust/src/lib.rs` décide des actions affichées et autorisées. `src/sessionadapter.cpp` relie ce cœur Rust à LibKWorkspace. `src/powerdialog.cpp` et `src/powerdialog.h` gèrent l’interface Qt.
- `kwin/contents/code/main.js` gère le raccourci. `kwin/metadata.json` déclare le script KWin.
- `tests/` contient les tests Qt et Node.js. Les tests unitaires Rust accompagnent le modèle. Le `README.md` décrit les dépendances et l’installation.

## Clarifier avant de décider

En cas de doute sur le besoin, le comportement attendu ou la portée d’un changement, pose une question précise et attends la réponse avant de trancher. Appuie-toi sur les décisions déjà confirmées. Poursuis les tâches qui peuvent avancer indépendamment.

## Développer et tester

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/plasma-shutdown-ui --preview
```

Respecte le style du C++17 et du JavaScript existants. Garde la logique d’alimentation distincte de l’interface. Installe Node.js pour que CTest exécute aussi les tests du raccourci. Simule les actions système pendant les tests. Pour un changement visible, vérifie le focus, la navigation clavier, la validation et l’annulation. Pour un changement du raccourci, vérifie les cas bureau vide, Meta+D et fenêtre active. Indique les vérifications réellement effectuées.

## Git et pull requests

Vérifie l’état du dépôt avec `git status --short`. Pour chaque fonctionnalité terminée et testée, crée un commit dédié avec son code, ses tests et la documentation associée. Avant de valider, relis les changements indexés avec `git diff --cached` et vérifie-les avec `git diff --cached --check`. Indexe les fichiers concernés par nom et préserve les modifications étrangères à la tâche.

Rédige les messages selon **Conventional Commits** avec un sujet court à l’impératif au format `type(périmètre): résumé`. Le périmètre est facultatif.

- `feat(kwin): ouvrir les options sur un bureau vide`
- `fix(dialog): annuler avec Entrée sur le bouton Annuler`
- `docs: préciser l’installation sous Plasma`

Si Git ou les tests sont indisponibles, signale le blocage et indique ce qui reste à vérifier ou à valider.

Dans la pull request, décris le comportement, indique les tests exécutés et leurs résultats, lie le ticket s’il existe et joins une capture pour les changements visuels.
