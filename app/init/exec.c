#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

struct ordre
{
    char * prog;
    int console;
    int uid;
};

struct ordre * curr_ordre;

struct ordre * saved_ordre;

int init_exec()
{
    saved_ordre = NULL;
    return 0;
}


int end_exec()
{
    int ret;
    if (saved_ordre != NULL)
    {
        //printf("Executing %s on console %d\n",saved_ordre->prog,saved_ordre->console);
        if ((ret = exec(saved_ordre->prog,saved_ordre->console,0)) < 0)
            printf("init: execution of %s failed: %d\n", saved_ordre->prog, ret);
        free(saved_ordre);
    }
    return 0;
}

int init_sub_exec(char * subsection)
{
    curr_ordre = malloc(sizeof(struct ordre));
    return 0;
}

int end_sub_exec(char * subsection)
{
    if(curr_ordre->console!=0)
    {
        //printf("execution de %s sur %d\n",curr_ordre->prog,curr_ordre->console);
        exec(curr_ordre->prog,curr_ordre->console,0);
        free(curr_ordre);
    } else saved_ordre = curr_ordre;
    return 0;
}

int assign_nombre_exec(char * nom,int a)
{
    if(!strcmp(nom,"uid")) curr_ordre->uid = a;
    if(!strcmp(nom,"console")) curr_ordre->console = a;
    return 0;
}

int assign_path_exec(char * nom,char * path)
{
    if(!strcmp(nom,"path")) curr_ordre->prog=path;
    return 0;
}

int assign_chaine_exec(char * nom,char * chaine)
{
    return 0;
}
