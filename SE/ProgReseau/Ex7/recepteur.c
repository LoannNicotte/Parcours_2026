/*
 * Auteur(s):
 Nicotte Loann
 */

#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFSIZE 100000

/* Adresse multicast */
#define MULTICAST_ADDR "224.2.2.1"

int main(int argc, char **argv) {
  int sfd, s, rsz, r;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  ssize_t nrecv;
  char buf[BUFSIZE];
  struct sockaddr_storage from;
  socklen_t fromlen;
  char host[NI_MAXHOST], service[NI_MAXSERV];
  struct ip_mreq mreq;  /* Structure pour rejoindre le groupe multicast */
  int reuse = 1;

  if (argc != 2) {
    printf("Usage: %s port\n", argv[0]);
    printf("Ecoute sur le groupe multicast %s\n", MULTICAST_ADDR);
    exit(EXIT_FAILURE);
  }

  /* Construction de l'adresse locale (pour bind) */
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_INET;            /* IPv4 pour multicast */
  hints.ai_socktype = SOCK_DGRAM;       /* Datagram socket */
  hints.ai_flags = AI_PASSIVE;          /* Pour l'adresse IP joker */
  hints.ai_protocol = 0;

  s = getaddrinfo(NULL, argv[1], &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }

  for (rp = result; rp != NULL; rp = rp->ai_next) {
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd == -1)
      continue;


    /* ajout de l'option SO_REUSEADDR qui permet a plusieurs recepteurs sur la meme machine d'ecouter le meme
     * port*/
    if (setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
      perror("setsockopt SO_REUSEADDR");
    }

    r = bind(sfd, rp->ai_addr, rp->ai_addrlen);
    if (r == 0)
      break;
    close(sfd);
  }

  if (rp == NULL) {
    perror("bind");
    exit(EXIT_FAILURE);
  }
  freeaddrinfo(result);

  /* Connextion au groupe multicast */
  mreq.imr_multiaddr.s_addr = inet_addr(MULTICAST_ADDR);
  mreq.imr_interface.s_addr = htonl(INADDR_ANY);

  if (setsockopt(sfd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
    perror("setsockopt IP_ADD_MEMBERSHIP");
    exit(EXIT_FAILURE);
  }
  printf("Inscrit au groupe multicast %s\n", MULTICAST_ADDR);

  /* Force la taille du buffer de reception */
  rsz = 80000;
  if (setsockopt(sfd, SOL_SOCKET, SO_RCVBUF, &rsz, sizeof(rsz)) == 0)
    printf("SO_RCVBUF: %d octets\n", rsz);
  else
    perror("setsockopt SO_RCVBUF");

  printf("En attente de messages sur le port %s...\n", argv[1]);

  /* Boucle de communication */
  for (;;) {
    fromlen = sizeof(from);
    nrecv = recvfrom(sfd, buf, BUFSIZE, 0, (struct sockaddr *)&from, &fromlen);
    if (nrecv == -1) {
      perror("Erreur en lecture socket");
      exit(EXIT_FAILURE);
    }
    printf("Recu %zd octets\n", nrecv);

    s = getnameinfo((struct sockaddr *)&from, fromlen,
                    host, NI_MAXHOST, service, NI_MAXSERV,
                    NI_NUMERICHOST | NI_NUMERICSERV);
    if (s == 0)
      printf("Emetteur '%s'  Port '%s'\n", host, service);
    else
      printf("Erreur: %s\n", gai_strerror(s));
  }

  /* deconnexion du groupe multicast */
  setsockopt(sfd, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq, sizeof(mreq));
  close(sfd);
  return 0;
}
