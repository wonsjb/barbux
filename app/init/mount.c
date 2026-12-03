#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

char section_name[255];
char _path[255];
char _module[255];
char _option[255];

char * g_path;
char * g_module;
char * g_option;

int init_mount()
{
    section_name[0] = 0;
    return 0;
}


int end_mount()
{
    return 0;
}

int init_sub_mount(char * subsection)
{
    strcpy(section_name,subsection);
    g_path = NULL;
    g_module = NULL;
    g_option = NULL;
    return 0;
}

int end_sub_mount(char * subsection)
{
    return mount(section_name, g_module, g_path, g_option);
}

int assign_nombre_mount(char * nom,int a)
{
    return 0;
}

int assign_path_mount(char * nom,char * path)
{
    if (!strcmp(nom, "path"))
    {
        strncpy(_path,path,254);
        g_path = _path;
    }
    else if (!strcmp(nom, "module"))
    {
        strncpy(_module,path,254);
        g_module = _module;
    }
    return 0;
}

int assign_chaine_mount(char * nom,char * chaine)
{
    if (!strcmp(nom,"option"))
    {
        strncpy(_option,chaine,254);
        g_option = _option;
    }
    return 0;
}
