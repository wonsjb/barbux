/* $Id: net.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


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

typedef struct network_dev
{
	int iobase;
	int irq;
	struct adresse_mac mac;
} network_dev_t;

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

struct network_driver
{
    const char * name;
    int (*init)(struct network_driver*);
    int (*close)(struct network_driver*);
    network_dev_t (*get_device)(const char * param);
    struct network_driver * next;
};

void init_all_network_drivers();
struct network_driver * get_first_network_driver();
struct network_driver * get_next_network_driver(struct network_driver *);
struct network_driver * get_network_driver_by_name(const char * name);

#define __driver_net __attribute__ ((used,__section__(".driver.net")))

#endif
