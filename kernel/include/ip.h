/* $Id: ip.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __IP_H
#define __IP_H
#include <net.h>

#define UDP_PROTOCOL 17
#define TCP_PROTOCOL 6
#define ICMP_PROTOCOL 1

struct ip_dev
{
    unsigned int ip;
    unsigned int masque;
    unsigned int broadcast;
    unsigned int gw;
    struct eth_dev * eth;
    char name[50];
};

// envoie d'un paquet ip sur le reseaux
// retourne la taille effectivement envoyé par ip
int send_over_ip(struct ip_dev * dev,int taille, unsigned char * buf, int protocole, unsigned int ip);

// Rajoute un paquet à la file IP
// Renvoie 0 si tout s'est bien passé
int add_top_ip(struct ip_dev * dev,int taille, unsigned char * buf, int protocole, unsigned int ip);
 
// par exemple : get_ip_int(192,168,0,5);
unsigned int get_ip_int(int ip0, int ip1, int ip2, int ip3);

// par exemple get_ip_str("192.168.0.5");
// non implémenté pour le moment
unsigned int get_ip_str(char * ip);


struct paquet_ip
{
  // grr, gcc inverse les 2 premiers champs
  unsigned lg_entete:4;
  unsigned version:4;
  unsigned char type;
  unsigned short lg_totale;
  unsigned short id;
  unsigned short frag;
  unsigned char ttl;
  unsigned char protocole;
  unsigned short checksum;
  unsigned int ip_source;
  unsigned int ip_dest;
};

unsigned int ip_str_to_int(unsigned char * ip);
struct ip_dev * get_ip_dev(unsigned int ip);
int do_add_ip(char * namedev, char * nameip, int id, unsigned int ip);
int add_to_ip(struct ip_dev * dev,int taille, unsigned char * buf, int protocole, unsigned int ip);
int taille_ip(unsigned char* buf);
int ip_new_safe(struct eth_dev * hdev, unsigned char* buf, int len);
int init_ip(void);
int kill_ip(void);

#endif
