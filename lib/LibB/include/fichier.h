#ifndef __FICHIER_H
#define __FICHIER_H

#include <size_t.h>

typedef struct
{
    void * buffer;
    int taille;
    int offset_global;
    int offset_relatif;
    int fichier;
} FILE;

FILE *fopen  (const char * name, const char * mode);
FILE *fdopen (int fildes, const char *mode);
FILE *freopen(const char * path, const char * mode, FILE * stream);

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite( const void *ptr, size_t size, size_t nmemb,FILE *stream);

void clearerr( FILE *stream);
int feof( FILE *stream);
int ferror( FILE *stream);
int fileno( FILE *stream);

int fclose( FILE *stream);
int fflush(FILE *stream);

void setbuf(FILE *stream, char *buf);
void setbuffer(FILE *stream, char *buf, size_t size);
void setlinebuf(FILE *stream);
int setvbuf(FILE *stream, char *buf, int mode , size_t size);

#define EOF -1


// defines pour les valeurs de errno

#define EINTR -15

#endif
