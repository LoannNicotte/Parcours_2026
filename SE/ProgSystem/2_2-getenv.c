/*
 * Auteur(s): Nicotte Loann
 *
 * Ce programme affiche la valeur d'une variable d'environnement
 * dont le nom est passé en paramètre.
 */

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  char *valeur = getenv(argv[1]);

  if (valeur == NULL) {
    printf("Variable '%s' non définie\n", argv[1]);
  } else {
    printf("%s=%s\n", argv[1], valeur);
  }

  exit(EXIT_SUCCESS);
}
