#include <fichier.h>

FILE *fopen  (const char * name, const char * mode)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
}

FILE *fdopen (int fildes, const char *mode)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

FILE *freopen(const char * path, const char * mode, FILE * stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
//    printf("%s : fonction non implémentée\n",__FUNCTION__);

    return read(stream->fichier,ptr,size*nmemb);
}

size_t fwrite( const void *ptr, size_t size, size_t nmemb,FILE *stream)
{
    
    //printf("%s : fonction non implémentée\n",__FUNCTION__);
    

    return write(stream->fichier,ptr,size*nmemb);

}
 
void clearerr( FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

int feof( FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

int ferror( FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

int fileno( FILE *stream)
{
//    printf("%s : fonction non implémentée\n",__FUNCTION__);

    return stream->fichier;
}

int fclose( FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

int fflush(FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

void setbuf(FILE *stream, char *buf)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

void setbuffer(FILE *stream, char *buf, size_t size)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

void setlinebuf(FILE *stream)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

int setvbuf(FILE *stream, char *buf, int mode , size_t size)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);

}

