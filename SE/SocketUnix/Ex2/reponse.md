Problèmes et solutions :
1. Messages fragmentés
Si un message dépasse 1024 octets, seule la première partie est lue. Il faudrait ajouter un protocole avec entête indiquant la taille du message, puis boucler les recv() jusqu'à recevoir le message complet.

2. Lectures interrompues par signaux
Une recv() interrompue par un signal retourne -1 avec errno = EINTR. Il faudrait boucler automatiquement en cas d'interruption : while (recv(...) < 0 && errno == EINTR) continue;

3. Écritures partielles
send() peut envoyer moins d'octets que demandés si le buffer réseau est plein. Il faudrait boucler jusqu'à avoir envoyé tous les octets, en gérant l'offset à chaque itération.

4. Buffer système saturé
Si les clients envoient plus vite que le serveur ne traite, des données se perdent. Il faudrait implémenter un buffer d'application (queue de messages) pour chaque client, en traitant les messages progressivement.

5. Fermetures brutales
Si un client se déconnecte pendant une opération, l'État du serveur peut devenir incohérent. Il faudrait vérifier l'état du client avant chaque opération et nettoyer les ressources proprement.

6. Pas de timeout
Le serveur peut bloquer indéfiniment sur select(). Il faudrait ajouter un timeout pour détecter les clients "morts" et les nettoyer automatiquement.