/* $Id: erreur.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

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
