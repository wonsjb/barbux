/* $Id: fichier.h,v 1.4 2006/09/17 20:54:07 barbux Exp $ */


#ifndef FICHIER_H
#define FICHIER_H

#include <btypes.h>

#define NB_FICHIER 10
#define BLOCK_FLAG 0x00000001

#define O_RDONLY 0x00000001
#define O_WRONLY 0x00000002

#define O_RDWR   ( O_RDONLY | O_WRONLY )

struct process;
struct stat;

struct fichier
{
    ssize_t (*write)(const char * src,ssize_t nb,struct fichier * fich);
    ssize_t (*read)(char * dest,ssize_t nb,struct fichier * fich);
    int (*close)(struct fichier * fich);
    int (*ioctl)(int call, void * param,struct fichier * fich);
    int (*fstat)(struct stat *buf,struct fichier * fich);
//    int (*seek)(int seek,struct fichier * fich);
    void * data;
    int param;
    int block;
    off_t pos;
    int state;
    int timeout;
    struct process * owner;
    int nb;
    ssize_t size;
};

struct process;

int create_fichier(struct process * proc);
int detruire_fichier(struct process* dest);

int get_first_libre(struct fichier ** dest);

int free_file_descriptor(struct fichier * p);
struct fichier * get_file_descriptor(struct process * p);

#endif
