/* $Id: fichier.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef FICHIER_H
#define FICHIER_H


#define NB_FICHIER 10
#define BLOCK_FLAG 0x00000001

#define O_RDONLY 0x00000001
#define O_WRONLY 0x00000002

#define O_RDWR   0x00000003

struct process;

struct fichier
{
    int (*write)(char * src,int nb,struct fichier * fich);
    int (*read)(char * dest,int nb,struct fichier * fich);
    int (*close)(struct fichier * fich);
    int (*ioctl)(int call, void * param,struct fichier * fich);
//    int (*seek)(int seek,struct fichier * fich);
    void * data;
    int param;
    int block;
    int pos;
    int state;
    int timeout;
    struct process * owner;
    int nb;
};

struct process;

int create_fichier(struct process * proc);
int detruire_fichier(struct process* dest);

int get_first_libre(struct fichier ** dest);

int free_file_descriptor(struct fichier * p);
struct fichier * get_file_descriptor(struct process * p);

#endif
