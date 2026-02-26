/* 
 * Auteur(s):
 */

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <sys/signal.h>

void (*sig_avant)(int);		/* pour la question 4.3 */
struct sigaction sa_int, sa_quit, sa_old;

void hdl_msg1(int n) {
  printf("Message 1: Signal INT recu\n");
}

void hdl_msg2(int n) {
  printf("Message 2: Signal INT recu\n");
}

void hdl_quit(int n) {
  /* Commutation avec sigaction: on échange les handlers */
  sigaction(SIGINT, &sa_old, &sa_int);  /* installe sa_old, récupère l'actuel dans sa_int */
  sa_old = sa_int;                       /* l'ancien devient le prochain à installer */
}

void hdl_sys1(int n) {
  printf("hdl_sys1: Signal recu: %d\n", n);

}


void travail() {
  /* Je travaille tres intensement !    */
  /* Ne cherchez pas a comprendre ;-) */
  /* Il n'y a rien a modifier ici     */
  const char msg[] = "-\\|/";
  const int sz = strlen(msg);
  int i = 0;

  for (;;) {
    write(STDOUT_FILENO, "\r", 1);
    usleep(100000);
    write(STDOUT_FILENO, " => ", 4);
    write(STDOUT_FILENO, &msg[i++], 1);
    if (i == sz) i = 0;
  }
}
void travail() __attribute__((noreturn));
/* Petit raffinement pour le compilateur: cette fonction ne termine pas */

//Meme apres un second envoie, le handler hdl_sys1 sera toujours utilise
int main() {
  printf("PID: %d\n", getpid());
  
  signal(SIGINT, hdl_msg1);   /* Ctrl+C → message 1 au départ */
  signal(SIGQUIT, hdl_quit);  /* Ctrl+\ → commute */
  sig_avant = hdl_msg2;       /* Le prochain handler à installer */
  
  travail();
}
