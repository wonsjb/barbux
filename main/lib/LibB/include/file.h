/**************************/
/* file.h                 */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/

#ifndef __FILE__H__
#define __FILE__H__

/* Ce fichier d'en tête gère les appels systèmes relatifs à la gestion de fichiers */


/********************************/
/* Définitions                  */
/********************************/
// Définitions de montage pour mount
#define MOUNT 0
#define UMOUNT 1

// Définitions des codes d'erreur pour open
#define ERR_NODISK -1 // Pas de disquette
#define ERR_NOFAT -2 // Disquette non Fat12
#define ERR_FNOF -3 // Fichier non trouvé
#define ERR_FLIMIT -4 // Trop de fichiers ouverts
#define ERR_INVFILE -5 // Nom de fichier invalide

// Définitions pour le mode pour seek
#define FROM_BEG 1 // Du début
#define FROM_CUR 2 // De la position courante
#define FROM_EBD 3 // De la fin


// Définition pour le mode d'ouverture
#define O_RDONLY 0x1
#define O_WRONLY 0x2
#define O_RDWR 0x3
#define O_CREAT 0x4
#define O_EXCL 0x8
#define O_NOCTTY 0x10
#define O_TRUNC 0x20
#define O_APPEND 0x40
#define O_NONBLOCK 0x80
#define O_NDELAY 0x80
#define O_SYNC 0x100
#define O_NOFOLLOW 0x200
#define O_DIRECTORY 0x400
#define O_LARGEFILE 0x800

/*******************************/
/* Structures                  */
/*******************************/
typedef struct heure
{
  char heures;
  char minutes;
  char secondes;
} heure;

typedef struct date
{
  char jour;
  char mois;
  int annee;
} date;

typedef struct fichier12
{
  char lfn;
  char nom[255];
  char ext[4];
  heure heuremodif;
  date datemodif;
  date dernieraccess;
  heure heurecreation;
  date datecreation;
  int taille;
  unsigned char attributs;
  unsigned short cluster;
} fichier12;

typedef struct vfs_fichier
{
  char nom[255];
  heure heuremodif;
  date datemodif;
  date dernieraccess;
  heure heurecreation;
  date datecreation;
  int taille;
} vfs_fichier;


/*******************************/
/* Appels système              */
/*******************************/

// Permet de monter ou démonter la disquette
int mount(const char * fs, const char * device, const char * destination, const char * option); // Appel système n°10

// Ouvre un fichier
int open(char * file, int type); // Appel système n°11

// Lit au plus nb octets à partir de la position courante
int read(int fd, char * data, int nb); // Appel système n°12

// Ecrit nb octets à partir de la position courante
int write(int fd, char * data, int nb); // Appel système n°13

// Déplace le fichier
int seek(int fd, int depl, int mode); // Appel système n°14

// Ferme le fichier
int close(int fd); // Appel système n°15

// Créé un pipe
int pipe(int uid); // Appel système n°16



#endif
