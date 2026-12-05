# Évaluation de CXX-Qt et Kirigami

Le prototype affiche les six libellés et affecte la sélection à une propriété Rust exposée par CXX-Qt. La validation et l’annulation ferment l’aperçu. Les essais ont utilisé Fedora 45, Rust et Cargo 1.99.1, Qt 6.11.2, Plasma et KWin 6.8.4, ainsi que Kirigami et le style Qt Quick Desktop 6.32.0. Le prototype utilise l’exemple Cargo de CXX-Qt 0.10.0. [Version CXX-Qt](https://github.com/KDAB/cxx-qt/releases/tag/v0.10.0) · [Documentation Kirigami](https://develop.kde.org/docs/getting-started/kirigami/)

## Comparaison sous Wayland

| Vérification | Qt Widgets | Prototype Kirigami |
| --- | --- | --- |
| Palette Breeze claire et sombre | Palette Plasma dans les deux modes | Mêmes couleurs de fond et de texte |
| Clavier | Focus initial sur Annuler. Tab et flèche bas accèdent aux choix. Entrée valide, Échap annule. | Même parcours testé. La flèche donne le focus au délégué sélectionné. |
| Arbre accessible Qt | Rôles `Dialog` et `List`, avec six éléments nommés | Rôles `Window` et `Client`, avec six éléments nommés |
| Démarrage et focus via KWin | Activation du service installé et focus vérifiés | Activation et focus vérifiés avec un adaptateur Qt D-Bus temporaire exposant le même appel `Show` |

Les tests clavier ont injecté les touches avec Qt Test. Le test d’activation a invoqué les actions de KGlobalAccel sur un KWin virtuel. L’arbre a été lu via `QAccessible`. Les annonces vocales d’Orca et le comportement des autres thèmes restent à vérifier.

L’application livrée utilise Qt Widgets. Les contrôles reproduits avec Kirigami ont une sémantique accessible différente. Les adopter demanderait d’ajouter CXX-Qt et son générateur de pont Rust/C++ à la compilation, ainsi que Qt Quick, Kirigami et le style Qt Quick Desktop aux dépendances d’exécution de l’interface.

LibKWorkspace expose `SessionManagement` dans l’en-tête C++ installé et dans le module `org.kde.kworkspace`. L’adaptateur de production appelle l’API C++ avec le mode de confirmation `Default`, qui suit la configuration de Plasma. [En-tête de Plasma Workspace](https://invent.kde.org/plasma/plasma-workspace/-/blob/v6.8.4/libkworkspace/sessionmanagement.h)

## Reproduire l’aperçu

Depuis la racine du dépôt, utilisez Qt 6 avec `qmake6`, les modules Qt Quick, Kirigami et le style Qt Quick `org.kde.desktop`. La première compilation peut télécharger les crates du verrou Cargo.

```sh
work=$(mktemp -d)
curl --fail --location https://codeload.github.com/KDAB/cxx-qt/tar.gz/refs/tags/v0.10.0 \
    -o "$work/cxx-qt.tar.gz"
tar -xzf "$work/cxx-qt.tar.gz" -C "$work"
source_dir="$work/cxx-qt-0.10.0"
example="$source_dir/examples/cargo_without_cmake"

cp experiments/kirigami/main.qml "$example/qml/main.qml"
sed -i '/^cxx-qt.workspace = true$/a cxx-qt-lib-extras.workspace = true' "$example/Cargo.toml"
sed -i 's/QGuiApplication, //; s/QGuiApplication::new()/cxx_qt_lib_extras::QApplication::new()/' "$example/src/main.rs"
sed -i '/^name = "qml-minimal-no-cmake"/,/^]/ s/^ "cxx-qt-lib",$/ "cxx-qt-lib",\n "cxx-qt-lib-extras",/' "$source_dir/Cargo.lock"

QMAKE="$(command -v qmake6)" cargo build --locked --manifest-path "$example/Cargo.toml"
QT_QUICK_CONTROLS_STYLE=org.kde.desktop "$source_dir/target/debug/qml-minimal-no-cmake"
```

`cxx-qt-lib-extras` fournit `QApplication`, utilisé par cet essai pour le style Qt Quick Desktop qui s’appuie sur Qt Widgets. L’entrée du verrou ajoute uniquement la référence à cette dépendance déjà présente dans l’espace de travail CXX-Qt. Lancez `./build/plasma-shutdown-ui --preview` pour comparer avec la fenêtre livrée.
