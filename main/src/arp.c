#include <ip.h>
#include<net.h>

#define ARP_PROTOCOL 0x0806

#define MAT_ETHERNET 0x0100
#define TYPE_IP 0x0008
#define LONG_MAC 6
#define LONG_IP 4
#define REQUETE 0x0100
#define REPONSE 0x0200


struct paquet_arp
{
    unsigned short materiel;
    unsigned short type;
    unsigned char long_mac;
    unsigned char long_protocol;
    unsigned short req_rep;
    struct adresse_mac mac_src;
    unsigned char ip_src[4];
    struct adresse_mac mac_dest;
    unsigned char ip_dest[4];
};

struct paquet_arp2
{
    struct adresse_mac mac_src;
    unsigned int ip_src;
}; 

struct adresse_mac ip2mac(unsigned int ip)
{
    struct adresse_mac mac;

    return mac;
}

int is_arp(unsigned char* buf)
{
    return (buf[16]==0x08 && buf[17]==0x06);
}

int taille_arp(unsigned char* buf)
{
    return 60;
}

int arp_new(struct eth_dev * dev,unsigned char* buf)
{
    struct paquet_arp * ptr;
    int i;
    ptr=(struct paquet_arp *)buf;
//    printk("paquet arp !!!\n");

    if(ptr->req_rep==REQUETE)
    {
//	for(i = 0; i < 42 ; i++) printk("%x ",buf[i] );
	
	
	
	if(compare_str_int(ptr->ip_dest,dev->ip->ip))
	{
	    struct paquet_arp arp;
	    unsigned char * b = (char*) &arp;
	    arp.materiel = MAT_ETHERNET;
	    arp.type = TYPE_IP;
	    arp.long_mac = LONG_MAC;
	    arp.long_protocol=LONG_IP;
	    arp.req_rep = REPONSE;
	    arp.mac_src=dev->mac;
	    memcpy(&arp.ip_src,&dev->ip->ip,4);
	    arp.mac_dest=ptr->mac_src;
	    memcpy(&arp.ip_dest,&(ptr->ip_src),4);
	
//	for(i = 0; i < 42 ; i++) printk("%x ",b[i] );
	
	    send_paquet(dev,&arp,sizeof(struct paquet_arp),ptr->mac_src,ARP_PROTOCOL);
	    
	    
//	    printk("paquet arp pour moi!!!\n");
	}
    }
    

    
    
    return 0;
}

int init_arp()
{
    return 0;
}

int kill_arp()
{
    return 0;
}
