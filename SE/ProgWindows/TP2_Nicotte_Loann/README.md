# TP2 - Gestion et Synchronisation de Threads

Ce projet présente la gestion, la synchronisation et la sécurisation de threads au moyen de bibliothèques et d'une application de contrôle WPF.

## PARTIE I : Création de la librairie "Premier" (.NET)
Le calcul des nombres premiers a été transformé en une **Bibliothèque de classes** `Lib_Premier.dll`. Ce composant est responsable du traitement asynchrone des nombres premiers.

## PARTIE II : Création de la librairie "Ballon" (WPF)
L'animation du ballon a été encapsulée dans une **Bibliothèque de classes WPF** `Lib_Ballon.dll`. Ce composant contient l'interface XAML et la logique de l'animation rebondissante.

## PARTIE III : Application Principale (WPF)
Une application WPF (`WpfLanceBallon` / `Appli_Threads`) a été créée pour orchestrer les éléments. Elle instancie les deux DLL en tant que références.
- **Lancement** : Des boutons permettent de lancer dynamiquement des threads "ballon" (threads STA) et "premier" (threads en arrière-plan).
- **Tracabilité** : Une liste (`ListBox`) référence les threads actifs à la volée avec leurs identifiants (ManagedThreadId).

## PARTIE IV : Suppression et cycle de vie des Threads
Des boutons de contrôle permettent de fermer proprement les threads selon des règles précises :
- **Dernier thread global / Ballon / Premier**.
- **Tous les Ballons / Tous les Premiers / La totalité**.
- Le code écoute également la croix rouge des fenêtres Ballon via l'évènement `Closed` pour nettoyer les listes de threads actives en temps réel.

## PARTIE V : Synchronisation (Menu Pause / Relance / Quit)
- **Menu Fichier > Pause / Relance** : Implémente un composant `ManualResetEvent` qui vient bloquer l'exécution des calculs ainsi que des événements graphiques de manière simultanée. La relance réactive les threads en un clic.
- **Menu Fichier > Quit** : Assure une terminaison propre (tue tous les threads restants puis kill l'application).

## PARTIE VI : Sécurisation des composants (Strong Name)
L'ensemble des assemblages (les librairies `Lib_Premier`, `Lib_Ballon` et l'application `WpfLanceBallon` / `Appli_Threads`) sont signés cryptographiquement via une clé de nom fort (`tp2.snk`) sans mot de passe, garantissant l'intégrité des composants générés.
