/*
 * Auteur(s):
 */

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <string.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#define BUF_SIZE 1024

int server;	/* socket du serveur en attente de connection */
char * sockname;	/* nom de la socket */

static inline int max(int x, int y) {
  return x > y ? x : y; 
}  
  
void hdlr_fin(int sig) {
  printf("Reception du signal %d. Arret du bus !\n", sig);
  close(server);
  unlink(sockname);
  exit(EXIT_SUCCESS);
}


int main(int argc, char **argv) {
  struct sockaddr_un a;
  int * clients;	/* sockets des clients */
  int max_clients;	/* nombre de clients */
  char buffer[BUF_SIZE];
  int r, i, j;
  ssize_t rd_sz, wr_sz;

  if (argc != 3) {
    fprintf(stderr,
      "Utilisation:\n\t%s <Unix socket path> <max clients>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /*
  * The SIGPIPE signal will be received if the peer has gone away
  * and an attempt is made to write data to the peer. Ignoring this
  * signal causes the write operation to receive an EPIPE error.
  * Thus, the user is informed about what happened.
  */
  signal(SIGPIPE, SIG_IGN);
  
  /* pour une terminaison propre sur QUIT TERM INT SEGV... */
  signal(SIGQUIT,  hdlr_fin);  /* Gestion du signal QUIT (Ctrl+\) */
  signal(SIGTERM, hdlr_fin);   /* Gestion du signal TERM (kill par défaut) */
  signal(SIGINT, hdlr_fin);    /* Gestion du signal INT (Ctrl+C) */
  signal(SIGSEGV, hdlr_fin);   /* Gestion du signal SEGV (erreur mémoire) */

  max_clients = atoi(argv[2]);
  clients = (int *) malloc( max_clients * sizeof(int) );
  for (i=0; i<max_clients; i++)	/* initialisation de cette structure */
    clients[i] = -1;	/* convention choisie  -1 = pas de client */ 


  /* creation de la socket serveur */
  if ((server = socket(AF_UNIX, SOCK_SEQPACKET, 0)) < 0) {  /* Création socket UNIX en mode SEQPACKET */
    perror("socket()");
    exit(EXIT_FAILURE);
  }

  /* preparation de la structure d'adresse de la socket serveur sur 
     laquelle on attend les connexions */
  memset(&a, 0, sizeof(a));
  a.sun_family = AF_UNIX;  /* Famille d'adresses UNIX (socket locale) */
  sockname = strncpy(a.sun_path, argv[1], 108 /*UNIX_PATH_MAX*/);  /* Copie du chemin de la socket */

  if (bind(server, (struct sockaddr *)&a, sizeof(a)) < 0) {  /* Liaison socket au chemin spécifié */
    perror("bind()");
    close(server);
    exit(EXIT_FAILURE);
  }
  if ( listen(server, max_clients) < 0 ) {  /* Mise en écoute avec file d'attente de taille max_clients */
    perror("listen()"); 
    close(server);
    exit(EXIT_FAILURE);
  }
  
  /* le corps du programme */
  printf("Demarrage du bus.\n");
  for (;;) {
    int nfds = 0;
    fd_set rd_set;  /* Catalogue des sockets interessantes en lecture */
    
    /* Nettoyage de ce catalogue */
    FD_ZERO(&rd_set);

    /* On y place les descripteurs interessants en lecture */
    /* On s'interesse a la socket du serveur pour d'eventuelles connexions */
    FD_SET(server, &rd_set);
    nfds = max(nfds, server);
    /* ajoute les sockets des clients */
    for (i=0; i<max_clients; i++) {
      if ( clients[i] > 0 ) {
        FD_SET(clients[i], &rd_set);
        nfds = max(nfds, clients[i]);
      }
    }

    /* Se bloque en attente de quelque chose d'interessant sur une socket */
    r = select(nfds + 1, &rd_set, NULL, NULL, NULL);  /* Surveillance des descripteurs (nfds+1, lecture seule, pas de timeout) */

    if (r == -1 && errno == EINTR)
      continue;
    if (r < 0) {
      perror("select()");
      exit(EXIT_FAILURE);
    }

    if (FD_ISSET(server, &rd_set)) {	/* on a une nouvelle connection */
      r = accept(server, NULL, NULL);  /* Acceptation d'une nouvelle connexion client */
      if (r < 0) {
	perror("accept()");
      } else {
        /* on recherche un emplacement de libre dans notre liste de clients */
        for (i=0; (i<max_clients) && (clients[i] > 0); i++);
        if (i < max_clients) {
          printf("Un nouveau client %d se connecte.\n", i);
          /* on y ajoute la socket du client */
          clients[i] = r;
        }
        else {
          printf("Plus de place pour un nouveau client.\n");
          close(r);
        }
      }
    }

    /* Traite les lectures possibles */
    /* Pour chaque donnee lue, on la renvoie a tous les autres */
    for (i=0; i<max_clients; i++) {
      if ( (clients[i] > 0) && FD_ISSET(clients[i], &rd_set)) {
        /* Hypothese : on lit le paquet d'un seul coup !
           Prevoir une buffer assez grand */
        rd_sz = recv(clients[i], buffer, BUF_SIZE - 1, 0);  /* Réception des données du client i */
	if (rd_sz < 0) {
	  perror("recv()");
	  fprintf(stderr, "...probleme avec le client %d\n",i);
          shutdown(clients[i], SHUT_RDWR);  /* Arrêt bidirectionnel de la communication */
          close(clients[i]);  /* Fermeture du descripteur */
          clients[i] = -1;  /* Marquage de l'emplacement comme libre */
        } else if (rd_sz == 0) {
          printf("Le client %d et partit.\n", i);
          close(clients[i]);  /* Fermeture de la connexion */
          clients[i] = -1;  /* Marquage comme libre */
        } else if (rd_sz > 0) {
          printf("Reception de %d octets du client %d : [\n", (int)rd_sz, i);
	  /* On ecrit sur la sortie standard */
          write(STDOUT_FILENO, buffer, rd_sz);  /* Affichage du message reçu sur la sortie standard */
          printf("]\n");
          /* Envoie le paquet (en un seul coup) a tous les autres clients */
          for (j=0; j<max_clients; j++) {
            if ( (clients[j] > 0) && (i != j) ) {
              wr_sz = send(clients[j], buffer, rd_sz, 0);  /* Envoi du message au client j */
              if ( wr_sz < 0 ) {
                /* cloture du client j */
                perror("send()");
                fprintf(stderr, "...probleme avec le client %d\n",j);
                shutdown(clients[j], SHUT_RDWR);  /* Arrêt de la communication */
                close(clients[j]);  /* Fermeture */
                clients[j] = -1;  /* Libération de l'emplacement */
              } else if (wr_sz == 0 ) {
                printf("Le client %d et partit.\n", j);
                close(clients[j]);  /* Fermeture de la connexion */
                clients[j] = -1;  /* Libération de l'emplacement */
              } else 
                printf("Envoie de %d octets au client %d.\n", (int)wr_sz, j);
            }
          }
        }
      }
    }
    
  }
  /* superflu apres la boucle infinie */
  exit(EXIT_SUCCESS);
}
