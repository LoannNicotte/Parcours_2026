/*
 * Auteur(s):
 Nicote Loann
 * 
 * Adaptation TCP -> UNIX/SOCK_SEQPACKET
 * Utilise PF_UNIX avec SOCK_SEQPACKET (orienté datagramme + connexion)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <signal.h>

#define BUFSIZE 512

int server_fd;     /* Socket serveur pour cleanup */
char *socket_path; /* Chemin de la socket pour cleanup */

/* Gestionnaire pour nettoyage propre de la socket */
void cleanup_handler(int sig) {
  (void)sig;
  printf("\nArret du serveur, nettoyage...\n");
  close(server_fd);
  unlink(socket_path);
  exit(EXIT_SUCCESS);
}

int main(int argc, char **argv) {
  int sfd, ns;
  struct sockaddr_un server_addr, client_addr;
  char buf[BUFSIZE];
  ssize_t nread, nwrite;
  socklen_t client_len;
  char *message = "Message a envoyer: ";

  if (argc != 2) {
    printf("Usage: %s <socket_path>\n", argv[0]);
    printf("Exemple: %s /tmp/unix_socket\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  socket_path = argv[1];

  /* Installation des gestionnaires de signaux */
  signal(SIGINT, cleanup_handler);
  signal(SIGTERM, cleanup_handler);
  signal(SIGPIPE, SIG_IGN);  /* Ignore les broken pipe */

  /* Nettoyage preventif de l'ancien fichier socket */
  unlink(socket_path);

  /* Creation de la socket UNIX avec SOCK_SEQPACKET */
  sfd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
  if (sfd == -1) {
    perror("socket");
    exit(EXIT_FAILURE);
  }
  server_fd = sfd; /* Pour le cleanup */

  /* Preparation de la structure d'adresse UNIX */
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sun_family = AF_UNIX;
  strncpy(server_addr.sun_path, socket_path, sizeof(server_addr.sun_path) - 1);

  /* Association de la socket au chemin fichier */
  if (bind(sfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
    perror("bind");
    close(sfd);
    exit(EXIT_FAILURE);
  }

  /* Mise en ecoute */
  if (listen(sfd, SOMAXCONN) == -1) {
    perror("listen");
    close(sfd);
    unlink(socket_path);
    exit(EXIT_FAILURE);
  }

  printf("Serveur UNIX/SOCK_SEQPACKET en ecoute sur '%s'\n", socket_path);
  printf("En attente de connexions clients...\n");

  for (;;) {
    /* Acceptation de connexions */
    client_len = sizeof(client_addr);
    ns = accept(sfd, (struct sockaddr *)&client_addr, &client_len);
    if (ns == -1) {
      perror("accept");
      continue; 
    }

    printf("Nouveau client connecte\n");

    /* Communication avec le client */
    for (;;) {
      /* Envoi du prompt */
      nwrite = write(ns, message, strlen(message));
      if (nwrite < 0) {
        perror("write");
        close(ns);
        break;
      }

      /* Reception d'un message complet */
      nread = read(ns, buf, BUFSIZE);
      if (nread == 0) {
        printf("Client deconnecte\n");
        close(ns);
        break;
      } else if (nread < 0) {
        perror("read");
        close(ns);
        break;
      }
      buf[nread] = '\0';
      printf("Message recu: '%s'\n", buf);
    }
  }

  /* Nettoyage */
  close(sfd);
  unlink(socket_path);
  return 0;
}
