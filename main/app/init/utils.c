#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>


int init_section(char * section)
{
    printf("ouverture de section %s\n",section);
    return 0;
}

int end_section(char * section)
{
    printf("fermeture de section %s\n",section);
    return 0;
}

int init_subsection(char * section, char * subsection)
{
    printf("%s : ouverture de subsection %s\n",section,subsection);
    return 0;
}

int end_subsection(char * section, char * subsection)
{
    printf("%s : fermeture de subsection %s\n",section,subsection);
    return 0;
}

int assign_ip(char * section, char * subsection,char * nom,int a,int b,int c,int d)
{
    if(subsection == NULL) subsection = "null";
    printf("%s.%s : %s=%d.%d.%d.%d (ip)\n",section,subsection,nom,a,b,c,d);
    return 0;
}

int assign_nombre(char * section, char * subsection,char * nom,int a)
{
    if(subsection == NULL) subsection = "null";
    printf("%s.%s : %s=%d (nombre)\n",section,subsection,nom,a);
    return 0;
}

int assign_path(char * section, char * subsection,char * nom,char * path)
{
    if(subsection == NULL) subsection = "null";
    printf("%s.%s : %s=%s (path)\n",section,subsection,nom,path);
    return 0;
}

int assign_chaine(char * section, char * subsection,char * nom,char * chaine)
{
    if(subsection == NULL) subsection = "null";
    printf("%s.%s : %s=%s (chaine)\n",section,subsection,nom,chaine);
    return 0;
}
