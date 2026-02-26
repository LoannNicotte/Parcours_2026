/*
 * Auteur(s):
 Nicotte Loann
 * 
 * EMETTEUR UDP MULTICAST
 * =======================
 * Ce programme envoie des donnees vers un groupe multicast.
 * Le multicast permet d'envoyer un seul paquet qui sera recu par
 * tous les recepteurs inscrits au groupe (communication 1 vers N).
 * 
 * Differences avec unicast :
 * - L'adresse de destination est une adresse multicast (224.x.x.x - 239.x.x.x)
 * - Un seul envoi atteint tous les membres du groupe
 * - Economie de bande passante par rapport a N envois unicast
 */

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define BUFSIZE 100000

/* Adresse multicast IPv4 
 * Plages reservees au multicast : 224.0.0.0 - 239.255.255.255
 * - 224.0.0.x : multicast local (non route)
 * - 224.0.1.x - 238.x.x.x : multicast global
 * - 239.x.x.x : multicast a portee limitee (administrativement) */
#define MULTICAST_ADDR "224.2.2.1"

int main(int argc, char **argv) {
  int sfd, s, volume;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  struct sockaddr *sa;
  socklen_t salen;
  char buf[BUFSIZE];
  ssize_t nsend;
  unsigned char ttl = 1;  /* TTL pour le multicast (1 = reseau local) */

  if (argc != 3) {
    printf("Usage: %s port_serveur volume\n", argv[0]);
    printf("Envoie vers l'adresse multicast %s\n", MULTICAST_ADDR);
    exit(EXIT_FAILURE);
  }

  volume = atoi(argv[2]);
  if (volume == 0 || volume > BUFSIZE) {
    fprintf(stderr, "Donnez un volume inferieur a %d octets\n", BUFSIZE);
    exit(EXIT_FAILURE);
  }

  /* Initialisation du buffer avec des 'a' */
  memset(buf, 'a', volume);

  /* =================================================================
   * RESOLUTION DE L'ADRESSE MULTICAST
   * =================================================================
   * On utilise getaddrinfo() pour obtenir la structure d'adresse
   * correspondant a l'adresse multicast.
   * AF_INET : on force IPv4 car le multicast IPv4 est plus simple. */
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_INET;            /* IPv4 pour multicast */
  hints.ai_socktype = SOCK_DGRAM;       /* Socket UDP (datagramme) */
  hints.ai_flags = 0;
  hints.ai_protocol = 0;

  s = getaddrinfo(MULTICAST_ADDR, argv[1], &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }

  for (rp = result; rp != NULL; rp = rp->ai_next) {
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd >= 0)
      break;
  }
  if (rp == NULL) {
    fprintf(stderr, "Impossible d'ouvrir une socket\n");
    exit(EXIT_FAILURE);
  }

  /* =================================================================
   * CONFIGURATION DU TTL MULTICAST (Time To Live)
   * =================================================================
   * Le TTL determine la portee du paquet multicast :
   * - TTL = 0  : paquet reste sur la machine locale uniquement
   * - TTL = 1  : paquet reste sur le reseau local (LAN)
   * - TTL = 32 : paquet peut traverser plusieurs sites
   * - TTL = 64 : paquet peut atteindre la region
   * - TTL = 128: paquet peut atteindre le continent
   * - TTL = 255: portee mondiale (illimitee)
   * 
   * Ici TTL=1 signifie que le paquet ne quittera pas le LAN. */
  if (setsockopt(sfd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl)) < 0) {
    perror("setsockopt IP_MULTICAST_TTL");
    exit(EXIT_FAILURE);
  }

  sa = malloc(rp->ai_addrlen);
  memcpy(sa, rp->ai_addr, rp->ai_addrlen);
  salen = rp->ai_addrlen;
  freeaddrinfo(result);

  /* Envoi donnees vers le groupe multicast */
  printf("Envoi de %d octets vers %s:%s\n", volume, MULTICAST_ADDR, argv[1]);
  nsend = sendto(sfd, buf, volume, 0, sa, salen);
  if (nsend < 0)
    perror("sendto");
  else
    printf("Envoye %zd octets\n", nsend);

  free(sa);
  close(sfd);
  exit(EXIT_SUCCESS);
}