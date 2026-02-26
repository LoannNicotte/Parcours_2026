/*
 * Auteur(s): Nicotte Loann
 *
 * Cet programme refait ce que fait la commande "ls". Il donne des
 * informnations sur les caracteristiques de fichiers dont le nom est passe
 * en parametre.
 *
 * Utilisation de la primitive stat(2) et de la fonction getpwuid(3).
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>

/* Petite fonction qui se charge d'envoyer les messages d'erreur
   et qui ensuite "suicide" le processus. */

void erreur_grave(char *msg) {
  perror(msg);
  exit(EXIT_FAILURE);
}

/* Fonction principale (fournie avec erreur(s?)) */

int main(int argc, char **argv) {
  // j'utilise une variable normale plutot qu'un pointeur
  struct stat status;
  int r;;

  // j'utilise le pointeur avec &
  r = stat(argv[1], &status);
  if (r < 0)
    erreur_grave("Stat");

  char* name1 = getpwuid(status.st_uid)->pw_name;
  char* name2 = getpwuid(1000)->pw_name;

  // je recupère le nom de l'utilisateur avec getpwuid(status.st_uid)->pw_name
  printf("Fichier %s:  mode: %X  Taille: %ld  Proprietaire: %s\n",
	argv[1], status.st_mode, status.st_size, name1);

  printf("Fichier %s:  mode: %X  Taille: %ld  Proprietaire: %s\n",
	argv[1], status.st_mode, status.st_size, name2);

  //Je remarque que name1 et name2 pointent vers la même chaîne de caractères.

  //stat() remplit une structure à taille fixe (facile à allouer par l'appelant),
  //tandis que getpwuid() doit gérer des chaînes de taille variable, donc elle utilise 
  //un buffer interne et retourne un pointeur.
  exit(EXIT_SUCCESS);
}
