#ifndef __FILE_H
#define __FILE_H

#include <mutex.h>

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
};
    
typedef struct filett filet;
     
/* déclaration: file ma_file */
typedef struct _file *file;
      
/* ma_file=creer_file() */
file creer_file();

/* file_vide(mafile) */
int file_vide(file f);

/* enfiler(mon_element_source,mafile) */
int enfiler(void * elt,file f);

/* mon_element_destination=dernier (ma_file) */
void * dernier(file f);

/* defiler (ma_file) */
int defiler(file f);

#endif
