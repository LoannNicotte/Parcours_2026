/*
 * Auteur(s):
 Nicote Loann
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <signal.h>

#define BUFSIZE 512

/* Variable globale pour acceder a la socket depuis le handler de signal */
int g_sfd;

/* Gestionnaire du signal SIGQUIT (Ctrl-\)
 * Envoie le caractere 'z' en donnee urgente */
void sigquit_handler(int sig) {
  char urgent_data = 'z';
  ssize_t n;
  
  (void)sig;  /* Eviter le warning "unused parameter" */
  
  /* Envoi de la donnee urgente avec le flag MSG_OOB (Out-of-Band) */
  n = send(g_sfd, &urgent_data, 1, MSG_OOB);
  if (n < 0) {
    perror("send OOB");
  } else {
    printf("\n[Client] Donnee urgente '%c' envoyee!\n", urgent_data);
  }
}

int main(int argc, char **argv) {
  int s, sfd, r;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  char buf[BUFSIZE], *pt;
  ssize_t nread, nwrite;

  if (argc != 3) {
    printf("Usage: %s nom_machine_distante port_serveur\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /*
   * Obtention de l'adresse IP du distant, a partir de son nom par
   * consultation du fichier /etc/hosts ou de la base hosts des NIS
   * ou du DNS (Domain Name Service)
   * cf. man getaddrinfo(3)
   */
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_UNSPEC;          /* IPv4 ou IPv6 */
  hints.ai_socktype = SOCK_STREAM;      /* Stream socket */
  hints.ai_flags = 0;
  hints.ai_protocol = 0;                /* Any protocol */

  s = getaddrinfo(argv[1], argv[2], &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }


  /* getaddrinfo() retourne une liste de structures d'adresses.
     On essaie chaque adresse jusqu'a ce que connect(2) reussisse.
     Si socket(2) (ou connect(2)) echoue, on (ferme la socket et on)
     essaie l'adresse suivante. cf man getaddrinfo(3) */
  for (rp = result; rp != NULL; rp = rp->ai_next) {

    /* Ouverture de la socket */
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd == -1)
      continue;

    /* Connexion au distant */
    r = connect(sfd, rp->ai_addr, rp->ai_addrlen);
    if (r != -1)
      break;            /* Succes */
    close(sfd);
  }

  if (rp == NULL) {     /* Aucune adresse valide */
    perror("connect");
    exit(EXIT_FAILURE);
  }
  freeaddrinfo(result); /* Plus besoin */

  /* Sauvegarder la socket dans la variable globale pour le handler */
  g_sfd = sfd;

  /* Installation du gestionnaire de signal SIGQUIT (Ctrl-\)
   * Quand l'utilisateur tape Ctrl-\, on envoie une donnee urgente */
  struct sigaction sa;
  sa.sa_handler = sigquit_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;  /* Redemarrer les appels systeme interrompus */
  if (sigaction(SIGQUIT, &sa, NULL) == -1) {
    perror("sigaction");
    exit(EXIT_FAILURE);
  }
  printf("[Client] Tapez Ctrl-\\ pour envoyer une donnee urgente\n");


  /* Dans ce qui suit, n'oubliez pas de tester le code de retour des
   * fonctions utilisees et d'emettre un message d'erreur avec perror(),
   * puis de sortir avec exit(). */

  /* Boucle de communication */
  for (;;) {
    /* Lecture socket */
    nread = read(sfd, buf, BUFSIZE);
    if (nread == 0) {
      printf("Connexion rompue\n");
      exit(EXIT_SUCCESS);
    } else if (nread < 0) {
      perror("read");
      exit(EXIT_FAILURE);
    }
    buf[nread] = '\0';
    /* Affichage ecran du message lu sur la socket */
    printf("Message recu '%s'", buf);

    /* Lecture clavier. Si on tape <Control-D>, gets() rend NULL
     * <Control-D> symbolise la fin de fichier, ici la terminaison
     * du client */
    pt = fgets(buf, BUFSIZE, stdin);
    if (pt == NULL) {
      printf("Sortie du client\n");
      exit(EXIT_SUCCESS);
    }
    nwrite = write(sfd, buf, strlen(buf));
    if (nwrite < 0) {
      perror("write");
      exit(EXIT_FAILURE);
    }
  }
}