#ifndef __ARP_H__
#define __ARP_H__

#include<net.h>

int init_arp(void);
int kill_arp(void);

struct adresse_mac ip2mac(unsigned int ip,struct eth_dev * dev);
int taille_arp(unsigned char* buf);
int arp_new(struct eth_dev * dev,unsigned char* buf);

#endif

