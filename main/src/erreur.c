#include<string.h>
char string_erreur[500];

void get_erreur(char * dest, int pid)
{
    strcpy(dest,string_erreur);
}

void put_erreur(char * src, int pid)
{
    strcpy(string_erreur,src);
}
