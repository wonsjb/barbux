#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

struct ordre
{
    unsigned int ip;
    char * dev;
    char * name;
    int id;
};

struct ordre * curr_ordre;

int init_network()
{
    return 0;
}

int end_network()
{
    return 0;
}

int init_sub_network(char * subsection)
{
    curr_ordre = malloc(sizeof(struct ordre));
    curr_ordre->name = subsection;
    return 0;
}

int end_sub_network(char * subsection)
{
    unsigned char * iip;
    add_ip(curr_ordre->dev,curr_ordre->name,curr_ordre->id,curr_ordre->ip);
    iip = (unsigned char *) &(curr_ordre->ip);
    printf("Ip added : %s => %d.%d.%d.%d\n",curr_ordre->name,iip[0],iip[1],iip[2],iip[3]);
    free(curr_ordre);
    return 0;
}

int assign_ip_network(char *nom,unsigned int ip)
{
    if(!strcmp(nom,"ip")) curr_ordre->ip = ip;
    return 0;
}

int assign_nombre_network(char * nom,int a)
{
    if(!strcmp(nom,"id")) curr_ordre->id=a;
    return 0;
}

int assign_path_network(char * nom,char * path)
{
    return 0;
}

int assign_chaine_network(char * nom,char * chaine)
{
    if(!strcmp(nom,"module")) curr_ordre->dev=chaine;
    return 0;
}
