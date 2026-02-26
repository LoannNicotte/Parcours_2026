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

#define BUFSIZE 512

int main(int argc, char **argv) {
  int sfd;
  struct sockaddr_un server_addr;
  char buf[BUFSIZE], *pt;
  ssize_t nread, nwrite;

  if (argc != 2) {
    printf("Usage: %s <socket_path>\n", argv[0]);
    printf("Exemple: %s /tmp/unix_socket\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /* Creation de la socket UNIX avec SOCK_SEQPACKET */
  sfd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
  if (sfd == -1) {
    perror("socket");
    exit(EXIT_FAILURE);
  }

  /* Preparation de la structure d'adresse du serveur */
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sun_family = AF_UNIX;
  strncpy(server_addr.sun_path, argv[1], sizeof(server_addr.sun_path) - 1);

  /* Connexion au serveur */
  if (connect(sfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
    perror("connect");
    close(sfd);
    exit(EXIT_FAILURE);
  }

  printf("Connecte au serveur '%s'\n", argv[1]);
  printf("Tapez vos messages (Ctrl+D pour quitter)\n\n");

  /* Boucle de communication */
  for (;;) {
    /* Reception du prompt du serveur */
    nread = read(sfd, buf, BUFSIZE);
    if (nread == 0) {
      printf("Connexion rompue par le serveur\n");
      break;
    } else if (nread < 0) {
      perror("read");
      break;
    }
    buf[nread] = '\0';
    /* Affichage du message recu */
    printf("%s", buf);

    /* Lecture clavier
     * Si on tape <Control-D>, fgets() rend NULL
     * <Control-D> symbolise la fin de fichier, ici la terminaison du client */
    pt = fgets(buf, BUFSIZE, stdin);
    if (pt == NULL) {
      printf("\nSortie du client\n");
      break;
    }

    /* Envoi du message au serveur */
    nwrite = write(sfd, buf, strlen(buf));
    if (nwrite < 0) {
      perror("write");
      break;
    }
  }

  /* Fermeture propre */
  close(sfd);
  return 0;
}