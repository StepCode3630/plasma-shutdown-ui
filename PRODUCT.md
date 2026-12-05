# Produit

Le projet ajoute une boîte de dialogue d’alimentation au bureau KDE Plasma. Alt+F4 l’ouvre après Meta+D ou quand le bureau est vide. Lorsqu’une fenêtre d’application a le focus, Alt+F4 demande sa fermeture normale.

La boîte suit le thème de Plasma. Elle permet d’éteindre, de redémarrer, de mettre en veille, de verrouiller et de fermer la session. La veille prolongée est proposée si elle est disponible. À l’ouverture, Éteindre est présélectionné si la session le permet. Entrée valide l’action choisie et Plasma applique son réglage de confirmation.

Le projet cible Plasma 6 sous Wayland. Le raccourci passe par KWin et les actions s’appuient sur le gestionnaire de session de Plasma.
