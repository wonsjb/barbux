#ifndef FICHIER_H
#define FICHIER_H

#define NB_FICHIER 10
#define BLOCK_FLAG 0x00000001

struct fichier
{
    int (*write)(void * src,int nb,struct fichier * fich);
    int (*read)(void * dest,int nb,struct fichier * fich);
    int (*close)(struct fichier * fich);
    void * data;
    int block;
    int pos;
    int state;
    int timeout;
    int nb;
};

int create_fichier(struct fichier ** dest);
int detruire_fichier(struct fichier ** dest);

#endif
