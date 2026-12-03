/* $Id: udp.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


#ifndef __BARBUX_UDP_HEADER_FILE
#define __BARBUX_UDP_HEADER_FILE

#include <file.h>

struct entete_udp
{
    unsigned short port_source;
    unsigned short port_dest;
    unsigned short longueur;
    unsigned short checksum;
};

struct udp_request;

struct udp_socket
{
    struct udp_request * request;
    unsigned char * buffer;
    file file_udp;
};

struct udp_request
{
    unsigned short port;
    struct ip_dev * dev;
    struct udp_socket * sock;
    struct udp_request * next;
};

struct paquet_udp
{
    unsigned short taille;
    unsigned short port;
    unsigned int ip;
    char data[4];   // en fait, beaucoup plus, car on fait un kalloc(sizeof(struct paquet_udp) + taille data);
};

struct udp_cksum
{
    unsigned int ip_source;
    unsigned int ip_dest;
    unsigned char zero;
    unsigned char proto;
    unsigned short taille;
    unsigned short port_source;
    unsigned short port_dest;
    unsigned short longueur;
    unsigned short checksum;
};
    
int new_udp(unsigned char * buf, int taille,struct ip_dev * dev, unsigned int ipsource);
int init_udp(void);
int kill_udp(void);

int open_sock_udp(struct fichier * fich,unsigned short port);

// For in kernel udp support
ssize_t read_udp(char * dest, ssize_t nb, struct fichier * fich);	
ssize_t write_udp(const char * from, ssize_t nb, struct fichier * fich);
int close_udp(struct fichier * fich);


#endif
