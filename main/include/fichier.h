#ifndef FICHIER_H
#define FICHIER_H


#define NB_FICHIER 10
#define BLOCK_FLAG 0x00000001

struct process;

struct fichier
{
    int (*write)(void * src,int nb,struct fichier * fich);
    int (*read)(void * dest,int nb,struct fichier * fich);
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

int create_fichier(struct fichier ** dest,struct process * proc);
int detruire_fichier(struct fichier ** dest);

#endif
