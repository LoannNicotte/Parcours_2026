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
#include <sys/stat.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>


#define BUFSIZE 512
enum TypeFichier { NORMAL, REPERTOIRE, ERREUR };

const char* OK200 = "HTTP/1.1 200 OK\r\n\r\n";
const char* ERROR403 = "HTTP/1.1 403 Forbidden\r\n\r\nAccess denied\r\n";
const char* ERROR404 = "HTTP/1.1 404 Not Found\r\n\r\nFile or directory not found\r\n";


/* Fonction typeFichier()
 * argument: le nom du fichier
 * rend une valeur de type enumeration delaree en tete du fichier
 * NORMAL, ou REPERTOIRE ou ERRREUR
 */
enum TypeFichier typeFichier(char *fichier) {
  struct stat status;
  int r;

  r = stat(fichier, &status);
  if (r < 0)
    return ERREUR;
  if (S_ISREG(status.st_mode))
    return NORMAL;
  if (S_ISDIR(status.st_mode))
    return REPERTOIRE;
  /* si autre type, on envoie ERREUR (a fixer plus tard) */
  return ERREUR;
}


/* envoiFichier()
 * Arguments: le nom du fichier, la socket
 * valeur renvoyee: true si OK, false si erreur
 * 
 * Cette fonction envoie le contenu d'un fichier au client via la socket.
 * Elle verifie d'abord les droits d'acces avec access() avant d'ouvrir le fichier.
 */
bool envoiFichier(char *fichier, int soc) {
  int fd;
  char buf[BUFSIZE];
  ssize_t nread;

  /* Verification des droits d'acces en lecture avec access()
   * R_OK teste si le fichier est lisible par le processus courant.
   * Si le fichier n'est pas accessible, on envoie une erreur 403 Forbidden */
  if (access(fichier, R_OK) != 0) {
    write(soc, ERROR403, strlen(ERROR403));
    return false;
  }

  /* Ouverture du fichier en lecture seule */
  fd = open(fichier, O_RDONLY);
  if (fd < 0) {
    /* Echec de l'ouverture (fichier supprime entre access() et open() ?) */
    write(soc, ERROR403, strlen(ERROR403));
    return false;
  }

  /* Envoi de l'entete HTTP 200 OK pour indiquer le succes */
  write(soc, OK200, strlen(OK200));

  /* Lecture et envoi du fichier par morceaux de BUFSIZE octets.
   * La boucle gere les fichiers de toute taille :
   * fichiers plus petits que BUFSIZE : une seule iteration
   * fichiers plus grands : plusieurs iterations jusqu'a EOF */
  while ((nread = read(fd, buf, BUFSIZE)) > 0)
    write(soc, buf, nread);

  close(fd);
  return true;
}


/* envoiRep()
 * Arguments: le nom du repertoire, la socket
 * valeur renvoyee: true si OK, false si erreur
 */
bool envoiRep(char *rep, int soc) {
  DIR *dp;
  struct dirent *pdi;
  char buf[1024], nom[1024];

  dp = opendir(rep);
  if (dp == NULL)
    return false;

  write(soc, OK200, strlen(OK200));
  sprintf(buf, "<html><title>Repertoire %s</title><body>", rep);
  write(soc, buf, strlen(buf));

  while ((pdi = readdir(dp)) != NULL) {
    snprintf(nom, sizeof(nom), "%s/%s", rep, pdi->d_name);
    
    if (typeFichier(nom) == REPERTOIRE) {
      snprintf(buf, sizeof(buf), "<img src=\"icons/folder.gif\"> <a href=\"%s/\">%s/</a><br>\n",
               pdi->d_name, pdi->d_name);
    } else {
      snprintf(buf, sizeof(buf), "<img src=\"icons/generic.gif\"> <a href=\"%s\">%s</a><br>\n",
               pdi->d_name, pdi->d_name);
    }
    write(soc, buf, strlen(buf));
  }
  
  /* Fermeture des balises HTML */
  sprintf(buf, "</body></html>");
  write(soc, buf, strlen(buf));
  
  /* Liberation des ressources */
  closedir(dp);
  return true;
}


void communication(int soc, struct sockaddr *from, socklen_t fromlen) {
  int s;
  char buf[BUFSIZE];
  ssize_t nread;
  char host[NI_MAXHOST];
  bool result;
  char *pf;
  enum op { GET, PUT } operation;


  /* Reconnaissance de la requete */
  nread = read(soc, buf, BUFSIZE);
  if (nread > 0) {
    if (strncmp(buf, "GET", 3) == 0)
      operation = GET;
  } else {
    perror("Erreur lecture socket");
    return;
  }

  switch (operation) {
    case GET:
      pf = strtok(buf + 4, " ");
      /* On pointe alors sur le / de "GET /xxx HTTP...
       * strtok() rend l'adresse du premier caractere
       * apres l'espace et termine le mot par '\0'
       */
      pf++; /* pour pointer apres le slash */
      /* pf pointe sur le nom du fichier suivant le / de la requete.
       * Si la requete etait "GET /index.html ...", alors pf pointe sur
       * le "i" de "index.html"
       */
      /* si le fichier est un fichier ordinaire, on l'envoie avec la fonction
       * envoiFichier().
       * Si c'est un repertoire, on envoie son listing avec la fonction
       * envoiRep().
       * Vous pouvez utiliser la fonction typeFichier() ci-dessous pour tester
       * le type du fichier.
       */

      /* Determination du type de la ressource demandee et traitement
       * approprie selon qu'il s'agit d'un fichier ou d'un repertoire */
      switch (typeFichier(pf)) {
        case NORMAL:
          /* Fichier ordinaire : on envoie son contenu */
          result = envoiFichier(pf, soc);
          break;
        case REPERTOIRE:
          /* Repertoire : on envoie le listing HTML du contenu */
          result = envoiRep(pf, soc);
          break;
        case ERREUR:
        default:
          /* Fichier/repertoire inexistant ou type non supporte : erreur 404 */
          write(soc, ERROR404, strlen(ERROR404));
          result = false;
          break;
      }
      break;
    default:
      break;
  }

  close(soc);
}


int main(int argc, char **argv) {
  int sfd, s, ns;
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  struct sockaddr_storage from;
  socklen_t fromlen;

  if (argc != 2) {
    printf("Usage: %s  port_serveur\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  /* 
   * GESTION DES PROCESSUS ZOMBIES
   * 
   * Quand un processus fils se termine, il reste en etat "zombie"
   * jusqu'a ce que le pere recupere son code de retour avec wait().
   * SA_NOCLDWAIT indique au noyau de ne pas creer de zombies :
   * les fils termines sont automatiquement nettoyes. */
  struct sigaction sa;
  sa.sa_handler = SIG_DFL;       
  sa.sa_flags = SA_NOCLDWAIT;    
  sigemptyset(&sa.sa_mask);      
  sigaction(SIGCHLD, &sa, NULL);

  /* 
   * CONFIGURATION DE L'ADRESSE DU SERVEUR
   * 
   * On utilise getaddrinfo() pour obtenir une adresse compatible
   * avec le systeme (IPv4 ou IPv6). */
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_INET6;      
  hints.ai_socktype = SOCK_STREAM; 
  hints.ai_flags = AI_PASSIVE      
                 | AI_V4MAPPED     
                 | AI_ALL;         
  hints.ai_protocol = 0;           

  /* Obtention de la liste des adresses possibles pour le port demande */
  s = getaddrinfo(NULL, argv[1], &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }

  /* On essaie chaque adresse retournee jusqu'a ce que bind() reussisse */
  for (rp = result; rp != NULL; rp = rp->ai_next) {
    /* Creation de la socket avec les parametres de l'adresse */
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd == -1)
      continue;  /* Echec, essayer l'adresse suivante */
    
    /* Attachement de la socket au port (bind) */
    if (bind(sfd, rp->ai_addr, rp->ai_addrlen) == 0)
      break;     /* Succes ! */
    close(sfd);  /* Echec du bind, fermer et essayer suivant */
  }

  if (rp == NULL) {
    /* Aucune adresse n'a fonctionne */
    perror("bind");
    exit(EXIT_FAILURE);
  }
  freeaddrinfo(result);  /* Liberation de la liste d'adresses */

  /* listen() configure la socket pour accepter les connexions entrantes.
   * SOMAXCONN = nombre max de connexions en attente dans la file */
  if (listen(sfd, SOMAXCONN) == -1) {
    perror("listen");
    exit(EXIT_FAILURE);
  }

  printf("Serveur web demarre sur le port %s\n", argv[1]);

  /* Pour chaque connexion, Le serveur cree un processus fils qui gere
   * la communication, pendant que le pere continue d'accepter. */
  for (;;) {
    /* Attente d'une connexion entrante */
    fromlen = sizeof(from);
    ns = accept(sfd, (struct sockaddr *)&from, &fromlen);
    if (ns == -1) {
      perror("accept");
      continue;  /* Erreur non fatale, on continue */
    }

    /* Creation d'un processus fils pour traiter cette connexion */
    pid_t pid = fork();
    if (pid == -1) {
      perror("fork");
      close(ns);
      continue;
    }

    if (pid == 0) {
      /* PROCESSUS FILS 
       * Ferme la socket d'ecoute
       * Traite la requete HTTP du client */
      close(sfd);
      communication(ns, (struct sockaddr *)&from, fromlen);
      exit(EXIT_SUCCESS);
    } else {
      /*  PROCESSUS PERE
       * Ferme la socket de connexion
       * Retourne attendre une nouvelle connexion */
      close(ns);
    }
  }
}
