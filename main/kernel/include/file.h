/* $Id: file.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __FILE_H
#define __FILE_H

#include <mutex.h>

#define ALL_READ 0x00000001
#define ONE_READ 0x00000002
#define WRITE_NO_BLOC 0x00000004
#define READ_NO_BLOC 0x00000008
#define STATIC_FILE 0x00000010

struct filett 
{
    void * tete;
    struct filett *corps;
};
   
struct _file 
{
    mutex_t mutex;
    mutex_t queue;
    struct filett *deb;
    struct filett *fin;
    int mode;
    int waiting;
    int size_max;
    int size;
    void ** static_tab;
    int static_deb;
    int static_fin;
};
    
typedef struct filett filet;
     
/* déclaration: file ma_file */
typedef struct _file *file;
      
/* ma_file=creer_file(ONE_READ, 0) */
// une taille nulle signifie une file dynamique
file creer_file(int mode, int static_size);

// detruit la file, defile tout et libere la mémoire
int cleanup_file(file f);

/* file_vide(mafile) */
int file_vide(file f);

/* enfiler(mon_element_source,mafile) */
int enfiler(void * elt,file f);

/* mon_element_destination=dernier (ma_file) */
void * dernier(file f);

/* defiler (ma_file) */
int defiler(file f);

// read bloquant
void * file_read(file f);

// write qui debloque le read bloquant
void file_write(file f,void * elt);


int destroy_file(file f);
int file_read_nobloc(file f,void ** res);
int file_remove(file f, struct process * p);

#endif
