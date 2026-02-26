/*
 * Auteur(s):
 Nicote Loann
 */

#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>

#define BUFSIZE 512

/* Variable globale pour acceder a la socket depuis le handler de signal */
int g_ns;

/* Gestionnaire du signal SIGURG
 * Appele quand des donnees urgentes arrivent sur la socket */
void sigurg_handler(int sig) {
  char oob_data;
  ssize_t n;
  
  (void)sig;  /* Eviter le warning "unused parameter" */
  
  /* Lecture de la donnee urgente avec le flag MSG_OOB */
  n = recv(g_ns, &oob_data, 1, MSG_OOB);
  if (n > 0) {
    printf("\n[Serveur] *** DONNEE URGENTE RECUE: '%c' ***\n", oob_data);
  } else if (n < 0) {
    perror("recv OOB");
  }
}

int main(int argc, char **argv) {
  int sfd, s, ns, r;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  char buf[BUFSIZE];
  ssize_t nread, nwrite;
  struct sockaddr_storage from;
  socklen_t fromlen;
  char host[NI_MAXHOST];
  char *message = "Message a envoyer: ";

  if (argc != 2) {
    printf("Usage: %s  port_serveur\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /* Construction de l'adresse locale (pour bind) */
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_INET6;           /* Force IPv6 */
  hints.ai_socktype = SOCK_STREAM;      /* Stream socket */
  hints.ai_flags = AI_PASSIVE;          /* Adresse IP joker */
  hints.ai_flags |= AI_V4MAPPED|AI_ALL; /* IPv4 remapped en IPv6 */
  hints.ai_protocol = 0;                /* Any protocol */

  s = getaddrinfo(NULL, argv[1], &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }

  /* getaddrinfo() retourne une liste de structures d'adresses.
     On essaie chaque adresse jusqu'a ce que bind(2) reussisse.
     Si socket(2) (ou bind(2)) echoue, on (ferme la socket et on)
     essaie l'adresse suivante. cf man getaddrinfo(3) */
  for (rp = result; rp != NULL; rp = rp->ai_next) {

    /* Creation de la socket */
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd == -1)
      continue;

    /* Association d'un port a la socket */
    r = bind(sfd, rp->ai_addr, rp->ai_addrlen);
    if (r == 0)
      break;            /* Succes */
    close(sfd);
  }

  if (rp == NULL) {     /* Aucune adresse valide */
    perror("bind");
    exit(EXIT_FAILURE);
  }
  freeaddrinfo(result); /* Plus besoin */

  /* Positionnement de la machine a etats TCP sur listen */
  if (listen(sfd, SOMAXCONN) == -1) {
    perror("listen");
    exit(EXIT_FAILURE);
  }

  for (;;) {
    /* Acceptation de connexions */
    fromlen = sizeof(from);
    ns = accept(sfd, (struct sockaddr *)&from, &fromlen);
    if (ns == -1) {
      perror("accept");
      exit(EXIT_FAILURE);
    }

    /* Reconnaissance de la machine cliente */
    s = getnameinfo((struct sockaddr *)&from, fromlen,
			host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);
    if (s == 0)
      printf("Debut avec client '%s'\n", host);
    else
      fprintf(stderr, "getnameinfo: %s\n", gai_strerror(s));

    /* Sauvegarder la socket de connexion pour le handler */
    g_ns = ns;

    /* Installation du gestionnaire de signal SIGURG
     * Ce signal est envoye quand des donnees urgentes arrivent */
    struct sigaction sa;
    sa.sa_handler = sigurg_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGURG, &sa, NULL) == -1) {
      perror("sigaction SIGURG");
    }

    /* Configurer la socket pour que CE processus recoive SIGURG
     * F_SETOWN indique quel processus doit recevoir les signaux
     * lies a cette socket (SIGURG, SIGIO) */
    if (fcntl(ns, F_SETOWN, getpid()) == -1) {
      perror("fcntl F_SETOWN");
    }
    printf("[Serveur] En attente de donnees (urgentes ou normales)...\n");

    for (;;) {
      nwrite = write(ns, message, strlen(message));
      if (nwrite < 0) {
	perror("write");
	close(ns);
	break;
      }
      nread = read(ns, buf, BUFSIZE);
      if (nread == 0) {
	printf("Fin avec client '%s'\n", host);
	close(ns);
	break;
      } else if (nread < 0) {
	perror("read");
	close(ns);
	break;
      }
      buf[nread] = '\0';
      printf("Message recu '%s'\n", buf);
    }
  }
}

/*
La donnée urgente TCP n'est pas une donnée prioritaire qui "double" les autres. 
C'est un simple marqueur qui indique la position d'un octet dans le flux normal.
*/
