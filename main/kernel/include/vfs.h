/* $Id: vfs.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


/************************************************
 * Barbux Virtual File System header file
 *
 *
 *
 ***********************************************/

#ifndef __BARBUX_VFS_HEADER_FILE
#define __BARBUX_VFS_HEADER_FILE

#include <process.h>

struct vfs_rep
{
    char * name;			// nom du repertoire

    struct vfs_rep * pere;			// typiquement ../
    struct vfs_rep * fils;			// pointeur vers le premier fils

    struct vfs_rep * next;			// repertoire suivant, dans le même repertoire père

    int (*open)(struct process * p,char * name,int type,struct vfs_rep * vfs);  // fonction open dans ce repertoire
    int (*kill)(struct process * p,char * name,struct vfs_rep * vfs);  // fonction kill dans ce repertoire
    int (*exec)(struct process * p,char * name,int console,int block ,struct vfs_rep * vfs);  // fonction exec dans ce repertoire
    int (*umount)(struct vfs_rep * vfs);

    int owner;				// pid du process qui a monté le fs
};


extern struct vfs_rep * root;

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



int vfs_open(struct process * p,char * name,int type);
int vfs_exec(struct process * p,char * name,int console,int block);
int vfs_umount(char * dest);
int vfs_mount(char * dest, int (*mount)(struct vfs_rep * racine));
int vfs_init();


#endif
