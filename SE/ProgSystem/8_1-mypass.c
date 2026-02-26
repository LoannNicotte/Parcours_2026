/* 
 * Auteur(s):
 */

#include <sys/time.h>
#include <stdio.h>
#include <termios.h>
#include <stdlib.h>
#define _XOPEN_SOURCE	/* Voir le man 3 crypt */
#include <unistd.h>
/* #include <crypt.h> */


#define BUFSIZE 64
char *c_key =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789./";

char getkey() {
  long nb;
  struct timeval tp;

  /* Obtenir le temps en microsecondes pour la graine */
  gettimeofday(&tp, NULL);
  /* Armer le generateur aleatoire avec les microsecondes */
  srandom(tp.tv_usec);
  /* Tirer un nombre entre 0 et 63 */
  nb = random() % 64;
  return c_key[nb];

}

int setsilent(struct termios *initial_term) {
  struct termios term;

  /* Sauvegarder les parametres actuels du terminal */
  tcgetattr(STDIN_FILENO, initial_term);
  /* Copier pour modification */
  term = *initial_term;
  /* Desactiver l'echo */
  term.c_lflag &= ~ECHO;
  /* Appliquer les nouveaux parametres */
  tcsetattr(STDIN_FILENO, TCSANOW, &term);
  return 0;
}

int restaure_term(struct termios *initial_term) {
  /* Restaurer les parametres d'origine */
  tcsetattr(STDIN_FILENO, TCSANOW, initial_term);
  return 0;
}

/*  a utiliser au 8.4 */
char *get_pass() {
  static char buf[BUFSIZE];
  char c;
  int i = 0;

  while ((c = getchar()) != '\n') {
    buf[i++] = c;
    putchar('*');
  }

  buf[i] = '\0';
  putchar('\n');
  return buf;
}


int main() {
  char buf[BUFSIZE], *pwd;
  struct termios initial_term;
  char key[3];  /* 2 caracteres + '\0' */

  /* Generer la cle de 2 caracteres aleatoires */
  key[0] = getkey();
  key[1] = getkey();
  key[2] = '\0';
  printf("key = %s\n", key);

  printf("Tapez votre mot de passe : ");
  fflush(stdout);
  setsilent(&initial_term);
  fgets(buf, BUFSIZE, stdin);
  printf("\n");

  /* Chiffrer le mot de passe avec crypt() */
  pwd = crypt(buf, key);
  printf("Mot de passe chiffre : %s\n", pwd);
  
  restaure_term(&initial_term);
  exit(EXIT_SUCCESS);
}
