# Options d’alimentation pour KDE Plasma

Sous Plasma 6 sur Wayland, **Meta+D**, puis **Alt+F4**, ouvre une boîte de dialogue d’alimentation. Sur un bureau vide, Alt+F4 suffit. Si une application a le focus, Alt+F4 demande sa fermeture normale. Cliquer sur le fond d’écran avec une application encore visible ne suffit pas à ouvrir la boîte.

La fenêtre propose l’arrêt, le redémarrage, la veille, la veille prolongée, le verrouillage et la fermeture de session selon les capacités de la session. Elle utilise le thème Qt de Plasma et respecte le réglage KDE de confirmation pour l’arrêt, le redémarrage et la fermeture de session.

Quand **Éteindre** est disponible, la fenêtre le présélectionne. Après **Alt+F4** sur le bureau, appuyez sur **Entrée** pour demander l’arrêt. Les flèches permettent de choisir une autre action et **Échap** ferme la fenêtre.

## Compiler et essayer

Le cœur Rust se compile avec Cargo (vérifié avec Rust/Cargo 1.99.1). CMake le lie statiquement et utilise le fichier de verrouillage en mode hors ligne. Il faut aussi un compilateur C++17, CMake, les fichiers de développement de Qt 6 (Base et Declarative), KDE Frameworks 6 (KConfig et KCoreAddons) et Plasma Workspace. Sur Fedora, les paquets correspondants sont `gcc-c++`, `cmake`, `qt6-qtbase-devel`, `qt6-qtdeclarative-devel`, `kf6-kconfig-devel`, `kf6-kcoreaddons-devel` et `plasma-workspace-devel`. Node.js permet d’exécuter les tests du script KWin.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/plasma-shutdown-ui --preview
```

CTest exécute les tests Rust, Qt, D-Bus et, avec Node.js installé, KWin. Le test D-Bus utilise Bash, `dbus-run-session` et `busctl` pour activer une installation temporaire sur un bus privé.

L’aperçu affiche les six options et simule leur validation. Les tests de la fenêtre se trouvent dans `tests/powerdialog-test.cpp`, et les cas du raccourci sont dans `tests/shortcut.test.cjs`.

Le test d’intégration facultatif lance KWin Wayland avec un écran virtuel, un bus privé et une configuration temporaire. Il vérifie l’attribution exclusive d’Alt+F4 au script, l’ouverture sur bureau vide, l’ouverture après Meta+D avec une application masquée et la fermeture d’une application active. Il invoque les raccourcis enregistrés via KGlobalAccel. Pour le reproduire, il faut `kwin_wayland`, `dbus-run-session` et Python 3 avec les modules `dbus` et `gi` (GLib).

```sh
cmake -S . -B build -DTEST_KWIN_WAYLAND=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Installer pour la session Plasma

```sh
cmake --install build --prefix "$HOME/.local"
```

Cette commande installe le binaire, le service D-Bus qui le lance à la demande et le script KWin. Elle utilise l’emplacement XDG utilisateur par défaut. Pour une session utilisant un autre répertoire de données utilisateur, les dossiers `share/dbus-1/services` et `share/kwin/scripts` de l’installation doivent être visibles dans les chemins de recherche D-Bus et KWin.

1. Dans **Configuration du système → Gestion des fenêtres → Scripts KWin**, activez **Options d’alimentation sur le bureau** et appliquez. Rouvrez la page si elle était déjà ouverte.
2. Dans les raccourcis de **KWin**, repérez **Close Window or Show Power Dialog** et attribuez-lui **Alt+F4**. Si Plasma signale un conflit, retirez **Alt+F4** de **Fermer la fenêtre**, puis attribuez-le à la nouvelle action.
3. Essayez **Meta+D**, **Alt+F4**, puis **Échap**. Vérifiez aussi qu’Alt+F4 ferme une fenêtre de test lorsqu’elle a le focus.

Pour revenir au comportement de Plasma, retirez le raccourci de **Close Window or Show Power Dialog**, réattribuez **Alt+F4** à **Fermer la fenêtre**, puis désactivez le script KWin.

Le modèle de session, le filtrage, l’aperçu et la validation des commandes se trouvent dans `rust/src/lib.rs`. L’adaptateur `src/sessionadapter.cpp` traduit les signaux de LibKWorkspace et exécute la commande validée avec les confirmations de Plasma. Le point d’entrée est `src/main.cpp`, la fenêtre est dans `src/powerdialog.cpp` et la logique de raccourci se trouve dans `kwin/contents/code/main.js`.

Le prototype CXX-Qt/Kirigami et les résultats de la comparaison avec Qt Widgets sont disponibles dans [l’évaluation du prototype](experiments/kirigami/README.md).
