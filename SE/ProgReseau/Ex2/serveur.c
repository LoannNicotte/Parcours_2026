/*
 * Auteur(s):
 Nicote Loann
 */

#include <netinet/in.h>
#include <netdb.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUFSIZE 512

/* Gestionnaire de signal pour eviter les zombies */
void sigchld_handler(int sig) {
  (void)sig;
  /* Recupere tous les fils termines sans bloquer */
  while (waitpid(-1, NULL, WNOHANG) > 0);
}

/* Fonction de communication avec le client */
void communication(int ns, const char *host) {
  char buf[BUFSIZE];
  ssize_t nread, nwrite;
  char *message = "Message a envoyer: ";

  for (;;) {
    nwrite = write(ns, message, strlen(message));
    if (nwrite < 0) {
      perror("write");
      break;
    }
    nread = read(ns, buf, BUFSIZE);
    if (nread == 0) {
      printf("Fin avec client '%s'\n", host);
      break;
    } else if (nread < 0) {
      perror("read");
      break;
    }
    buf[nread] = '\0';
    printf("Message recu de '%s': '%s'\n", host, buf);
  }
  close(ns);
}

int main(int argc, char **argv) {
  int sfd, s, ns, r;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  struct sockaddr_storage from;
  socklen_t fromlen;
  char host[NI_MAXHOST];
  pid_t pid;
  struct sigaction sa;

  if (argc != 2) {
    printf("Usage: %s  port_serveur\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /* Installation du gestionnaire de signal SIGCHLD */
  sa.sa_handler = sigchld_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;  /* Redemarrer les appels systeme interrompus */
  if (sigaction(SIGCHLD, &sa, NULL) == -1) {
    perror("sigaction");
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
      continue;  /* Ne pas quitter, continuer a accepter */
    }

    /* Reconnaissance de la machine cliente */
    s = getnameinfo((struct sockaddr *)&from, fromlen,
			host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);
    if (s == 0)
      printf("Debut avec client '%s'\n", host);
    else
      fprintf(stderr, "getnameinfo: %s\n", gai_strerror(s));

    /* Creation d'un processus fils pour gerer la communication */
    pid = fork();
    if (pid == -1) {
      perror("fork");
      close(ns);
      continue;
    }

    if (pid == 0) {
      /* Processus fils : gere la communication */
      close(sfd);  /* Le fils n'a pas besoin de la socket d'ecoute */
      communication(ns, host);
      exit(EXIT_SUCCESS);
    } else {
      /* Processus pere : continue a accepter des connexions */
      close(ns);  /* Le pere n'a pas besoin de la socket de connexion */
    }
  }
}

/*
Le port attribué au client est le port 33718. 

Proto   Recv-Q    Send-Q      Local Address          Foreign Address           State       PID/Program name    
tcp       0         0        127.0.0.1:33718         127.0.0.1:12345         ESTABLISHED    1226/./client
*/
