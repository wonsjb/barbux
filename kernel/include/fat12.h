/* $Id: fat12.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


/**********************/
/* fat12.h            */
/**********************/

#include <fichier.h>
#include <vfs.h>

// Une entrée standard de fichier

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

/***************************************/
/* Structure vortex                    */
/***************************************/
typedef struct Vortex
{
  // Attributs généraux
  // 0 -> rootdir
  // 1 -> fichier normal
  // 2 -> directory
  int typefichier;
  int ID;

  // Attributs du fichier
  fichier12 f12;
  // Nom du père
  char prec[256];

  // Secteur actuel
  unsigned char secteur[512];
  int CurSecteur;
  int Current; // Position actuelle dans le secteur
  char Dirty; // 0 -> le secteur est chargé, sinon non

} Vortex;


/***************************************/
/* Interface des fonctions d'accès     */
/***************************************/

// Monte le fichier
// 0 -> monte le truc
// 1 -> démonte le truc
int fat12_mount(struct vfs_rep * racine);
int fat12_umount(struct vfs_rep * racine);


// Ouvre le fichier ou la directory,
// renvoie le numéro du fichier
// -1: pas de disquette
// -2: disquette non FAT12
// -3: fichier non trouvé
// -4: trop de fichiers ouverts
// -5: nom de fichier invalide

int openf(char * nom,Vortex ** vort, int type);

int writef(Vortex * f, char * data, int nb);


// Se déplace de n caractères à partir de la position de début, ou du
// pointeur courant.
// pos = 0: à partir du pointeur courant
// pos = 1: à partir du début
int seekf(Vortex * nf, int dec, int form);


// Lit nb caractères du fichier si celui-ci est un fichier "standard",
// lit les nb prochaines entrées de fichier si celui-ci est un répertoire
// Renvoie le nombre d'octets lus, ou le nombre d'entrées lues
int readf(Vortex * f, char * data, int nb);

// Ferme proprement le fichier
void closef(Vortex ** nf);

int open_fat_12(struct process * p, char * name, int param,struct vfs_rep * vfs);
int exec_fat_12(struct process * p, char * name, int console,int bloc,struct vfs_rep * vfs);
int read_fat_12(char * dest, int nb, struct fichier * fich);
int write_fat_12(char * dest, int nb, struct fichier * fich);
int close_fat_12(struct fichier * fich);
