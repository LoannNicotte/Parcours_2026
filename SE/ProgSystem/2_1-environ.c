/*
 * Auteur(s): Nicotte Loann
 *
 * Ce programme affiche le contenu du tableau environ
 * qui contient toutes les variables d'environnement.
 */

#include <stdio.h>
#include <stdlib.h>

extern char **environ;

int main(int argc, char **argv) {
  char **env = environ;

  while (*env != NULL) {
    printf("%s\n", *env);
    env++;
  }

  exit(EXIT_SUCCESS);
}
