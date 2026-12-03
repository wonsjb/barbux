#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

int init_console()
{
    return 0;
}


int end_console()
{
    return 0;
}

int init_sub_console(char * subsection)
{
    return 0;
}

int end_sub_console(char * subsection)
{
    return 0;
}

int assign_nombre_console(char * nom,int a)
{
    
    if (!strcmp(nom,"nb"))
    {
	int i;
//	printf("creation de %d consoles\n",a);
	for(i=1;i<a;i++) console_create();
    }
    return 0;
}

int assign_path_console(char * nom,char * path)
{
    return 0;
}

int assign_chaine_console(char * nom,char * chaine)
{
    return 0;
}
