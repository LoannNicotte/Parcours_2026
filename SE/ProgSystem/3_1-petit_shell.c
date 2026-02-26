/* 
 * Auteur(s):
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define TABSIZE 512

int main() {
  int pid, longueur;
  char tab[TABSIZE], *s;

  for (;;) {
    fputs("petit_shell...> ", stdout);	/* Affichage d'un prompt */
    s = fgets(tab, TABSIZE, stdin); 

    if (s == NULL) {
      fprintf(stderr, "Fin du Shell\n");
      exit(EXIT_SUCCESS);
    }

    longueur = strlen(s);
    tab[longueur - 1] = '\0';

    pid = fork();

    if (pid > 0) {
      /* Pere: attendre la fin du fils */
      wait(NULL);
    } else {
      /* Fils: executer la commande (sans recherche dans PATH)*/
      // execl(tab, tab, NULL);
     
      /* Fils: executer la commande (recherche dans PATH) */
      execlp(tab, tab, NULL);
      
      fprintf(stderr, "Erreur dans le exec\n");
      // en cas d'erreur, on termine le fils sinon le processus fils continue
      exit(EXIT_FAILURE);
    }

  }
}
