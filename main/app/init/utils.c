#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>


int init_section(char * section)
{
    if(!strcmp(section,"network")) {init_network(); return 0;}
    if(!strcmp(section,"console")) {init_console(); return 0;}
    if(!strcmp(section,"exec")) {init_exec(); return 0;}
    if(!strcmp(section,"mount")) {init_mount(); return 0;}
    printf("Error : %s section unknown. Can't continue.\n",section);
    return -1;
}

int end_section(char * section)
{

    if(!strcmp(section,"network")) {end_network(); return 0;}
    if(!strcmp(section,"console")) {end_console(); return 0;}
    if(!strcmp(section,"exec")) {end_exec(); return 0;}
    if(!strcmp(section,"mount")) {end_mount(); return 0;}
    return -1;
}

int init_subsection(char * section, char * subsection)
{
    if(!strcmp(section,"network")) {init_sub_network(subsection); return 0;}
    if(!strcmp(section,"console")) {init_sub_console(subsection); return 0;}
    if(!strcmp(section,"exec")) {init_sub_exec(subsection); return 0;}
    if(!strcmp(section,"mount")) {init_sub_mount(subsection); return 0;}
    return -1;
}

int end_subsection(char * section, char * subsection)
{
    if(!strcmp(section,"network")) {end_sub_network(subsection); return 0;}
    if(!strcmp(section,"console")) {end_sub_console(subsection); return 0;}
    if(!strcmp(section,"exec")) {end_sub_exec(subsection); return 0;}
    if(!strcmp(section,"mount")) {end_sub_mount(subsection); return 0;}
    return -1;
}

int assign_ip(char * section, char * subsection,char * nom,int a,int b,int c,int d)
{
    unsigned int ip;
    unsigned char * buf;
    buf=(unsigned char *) & ip;
    buf[0]=(unsigned char) a;
    buf[1]=(unsigned char) b;
    buf[2]=(unsigned char) c;
    buf[3]=(unsigned char) d;
    if(!strcmp(section,"network")) assign_ip_network(nom,ip);
    return 0;
}

int assign_nombre(char * section, char * subsection,char * nom,int a)
{
    if(!strcmp(section,"network")) {assign_nombre_network(nom,a); return 0;}
    if(!strcmp(section,"console")) {assign_nombre_console(nom,a); return 0;}
    if(!strcmp(section,"exec")) {assign_nombre_exec(nom,a); return 0;}
    if(!strcmp(section,"mount")) {assign_nombre_mount(nom,a); return 0;}
   
    return 0;
}

int assign_path(char * section, char * subsection,char * nom,char * path)
{
    if(!strcmp(section,"network")) {assign_path_network(nom,path); return 0;}
    if(!strcmp(section,"console")) {assign_path_console(nom,path); return 0;}
    if(!strcmp(section,"exec")) {assign_path_exec(nom,path); return 0;}
    if(!strcmp(section,"mount")) {assign_path_mount(nom,path); return 0;}
   
    return 0;
}

int assign_chaine(char * section, char * subsection,char * nom,char * chaine)
{
    if(!strcmp(section,"network")) {assign_chaine_network(nom,chaine); return 0;}
    if(!strcmp(section,"console")) {assign_chaine_console(nom,chaine); return 0;}
    if(!strcmp(section,"exec")) {assign_chaine_exec(nom,chaine); return 0;}
    if(!strcmp(section,"mount")) {assign_chaine_mount(nom,chaine); return 0;}
   
    return 0;
}
