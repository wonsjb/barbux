/* $Id: net.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __NET_H
#define __NET_H
#include<ip.h>
struct adresse_mac
{
    unsigned char a0;
    unsigned char a1;
    unsigned char a2;
    unsigned char a3;
    unsigned char a4;
    unsigned char a5;
};


struct eth_dev
{
    int iobase;
    int irq;
    struct adresse_mac mac;
    struct ip_dev * ip;
    int (*write)(struct eth_dev*, int count, const unsigned char *buf);
    int start_page;
};

void decode_paquet(struct eth_dev * dev, unsigned char * buf, int taille);
unsigned short res_to_intel(unsigned short taille);

struct paquet_eternet
{
    struct adresse_mac dest;
    struct adresse_mac src;
    short protocol;
};
    
int send_paquet(struct eth_dev * dev, unsigned char * buf, int taille, struct adresse_mac mac, unsigned short protocol);
int init_net();

struct eth_dev * get_eth_by_name(char * name, int id);
unsigned char * get_net_buffer();


#endif
