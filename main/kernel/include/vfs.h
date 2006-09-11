/* $Id: vfs.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


/************************************************
 * Barbux Virtual File System header file
 *
 *
 *
 ***********************************************/

#ifndef __BARBUX_VFS_HEADER_FILE
#define __BARBUX_VFS_HEADER_FILE

struct fichier;
struct stat;
struct block_dev;
struct fs_driver;

struct vfs_rep
{
    char * name;			// nom du repertoire

    struct vfs_rep * pere;			// typiquement ../
    struct vfs_rep * fils;			// pointeur vers le premier fils

    struct vfs_rep * next;			// repertoire suivant, dans le même repertoire père

    int (*open)(struct fichier * fich,const char * name,int type,struct vfs_rep * vfs);  // fonction open dans ce repertoire
    int (*unlink)(const char * name, struct vfs_rep * vfs);  // fonction unlink dans ce repertoire
    int (*stat)(struct stat *, const char * name,struct vfs_rep * vfs);  // fonction stat dans ce repertoire
    int (*exec)(const char * name,int console,int block ,struct vfs_rep * vfs);  // fonction exec dans ce repertoire
    int (*umount)(struct vfs_rep * vfs);
	
	int (*label)(char *label, struct vfs_rep * vfs);

    int owner;				// pid du process qui a monté le fs

	void * data;   // private data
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



int vfs_open(struct fichier * p,const char * name,int type);
int vfs_stat(struct stat * p,const char * name);
int vfs_unlink(struct fichier * p,const char * name);
int vfs_rename(const char *oldpath, const char *newpath);

int vfs_exec(const char * name,int console,int block);
int vfs_umount(const char * dest);
int vfs_mount(const char * dest, struct fs_driver * fs, struct block_dev * device);
int vfs_init();


#endif
