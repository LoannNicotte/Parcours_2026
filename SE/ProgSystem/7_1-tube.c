/* 
 * Auteur(s):
 * Programme avec tube de communication pere-fils
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
  int tube[2];  /* tube[0] = lecture, tube[1] = ecriture */
  int pid;
  char buf[256];
  int n;

  /* Creation du tube */
  pipe(tube);
 
  /* Creation du fils */
  pid = fork();

  /* Creation du fils */
  pid = fork();

  if (pid < 0) {
    perror("fork");
    exit(EXIT_FAILURE);
  }

  if (pid != 0) {
    /* PROCESSUS PERE */
    
    /* Ferme le cote lecture du tube (on n'en a pas besoin) */
    close(tube[0]);
    
    /* Redirige stdout vers le tube */
    dup2(tube[1], STDOUT_FILENO);
    close(tube[1]);  /* Ferme l'ancien descripteur */

    /* Lit le clavier et ecrit dans stdout (= le tube) */
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
      write(STDOUT_FILENO, buf, n);
    }

    /* Attend la fin du fils */
    wait(NULL);

  } else {
    /* PROCESSUS FILS */
    
    /* Ferme le cote ecriture du tube (on n'en a pas besoin) */
    close(tube[1]);
    
    /* Redirige stdin vers le tube */
    dup2(tube[0], STDIN_FILENO);
    close(tube[0]);  /* Ferme l'ancien descripteur */

    /* Lit stdin (= le tube) et affiche a l'ecran (stderr) */
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
      write(STDERR_FILENO, "[FILS] ", 7);
      write(STDERR_FILENO, buf, n);
    }
  }

  return EXIT_SUCCESS;
}
