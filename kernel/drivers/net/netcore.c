/* $Id: netcore.c,v 1.3 2006/01/14 15:16:42 barbux Exp $ */

#include <ip.h>
#include <net.h>
#include <arp.h>
#include <ip.h>
#include <lo.h>
#include <ne2k.h>
#include <string.h>
#include <stdio.h>
#include <kalloc.h>
#include <barbux.h>

int add_eth(char * name, int id,struct eth_dev * eth);

struct modules_eth
{
    struct eth_dev * eth;
    char name[50];
    int id;
};

static struct modules_eth * modules;

unsigned short res_to_intel(unsigned short taille)
{
    unsigned short i;
    unsigned char * ptr;
    ptr = (unsigned char *) &taille;

    i=((ptr[0] & 0xff) << 8) + (ptr[1] & 0xff);

    return i;
}


void decode_paquet(struct eth_dev * dev,unsigned char * buf, int taille)
{
    struct paquet_eternet * pack;
    int nb=taille;
    int ptr=0;
    int i;

    while(nb>255)
    {
	pack = (struct paquet_eternet *) (buf+ptr+4);
	if(pack->protocol == 0x0608)
	{
	    i=((taille_arp(buf+ptr)&0xff00)+0x100);
	    if (i <= 0 || i > nb) break;
	    arp_new(dev,buf+ptr+4+6+6+2);
	    nb-=i;
	    ptr+=i;
	    continue;
	}
	if(pack->protocol == 0x0008)
	{
	    i=((taille_ip(buf+ptr)&0xff00)+0x100);
	    if (i <= 0 || i > nb) break;
	    ip_new_safe(dev, buf+ptr+4+6+6+2, nb - 18);
	    nb-=i;
	    ptr+=i;
	    continue;
	}
	break;
    }	
}

static unsigned char * paquet_tmp;
static unsigned char * paquet_entrant;

#define MAX(a,b) ((a>b)?a:b)
#define MIN(a,b) ((a<b)?a:b)

int send_paquet(struct eth_dev * dev,unsigned char * buf, int taille, struct adresse_mac mac,unsigned short protocol)
{
    struct paquet_eternet tmp;
    tmp.dest = mac;
    tmp.src = dev->mac;
    tmp.protocol = res_to_intel(protocol);
    memcpy(paquet_tmp, &tmp, sizeof(struct paquet_eternet));
    memcpy(paquet_tmp + sizeof(struct paquet_eternet), buf, MIN(taille, 1500));

    dev->write(dev,MIN(taille, 1500)+sizeof(struct paquet_eternet),paquet_tmp);
    
    return MIN(taille, 1500);
}

unsigned char * get_net_buffer()
{
    return paquet_entrant;
}

struct eth_dev device_ne2k;
//struct ip_dev device_ip;

int init_net()
{
    int i;
    struct eth_dev * tmp;
    
    printk ("Initialisation du reseau...\n");

    paquet_tmp = (unsigned char *) kalloc(1600);
    paquet_entrant = (unsigned char *) kalloc(0x10000);

    modules=(struct modules_eth *) kalloc(20*sizeof(struct modules_eth));
   
    for(i=0;i<20;i++)
    {
	modules[i].eth = NULL;
    }
    
    
    if(init_ip()<0)
    {
	printk("La pile ip ne peut etre initialisée\n");
	goto noip;
	}
    
    if(init_arp()<0)
    {
	printk("La pile arp ne peut etre initialisée\n");
	goto noarp;
	}
    
    device_ne2k.iobase = 0x220;
    device_ne2k.irq = 5;
    init_ne2k(&device_ne2k);
  

    add_eth("ne2k",0,&device_ne2k);

    tmp = kalloc(sizeof(struct eth_dev));
    
    init_lo(tmp);

    add_eth("lo",0,tmp);
    
    
//    modules[0].eth = &device_ne2k;
//    strcpy(modules[0].name,"ne2k");
//    modules[0].id=0;
   

//   device_ne2k.ip = &device_ip;
//    device_ip.eth = &device_ne2k;

//   add_dev_to_ip(&device_ne2k,ip_create(get_ip_int(10,0,0,2),"eth0"));

    
//     do_add_ip("ne2k","eth0",0,get_ip_int(10,0,0,2));
    
    //testnet(&device_ne2k);
//   while(1);
  
    return 0;
    
noarp:
    kill_arp();
noip:
    kill_ip();
    return -1;
    
}

struct eth_dev * get_eth_by_name(char * name, int id)
{
    int i;
    for(i=0;i<20;i++)
    {
	if(modules[i].eth!=NULL)
	    if(!strncmp(name,modules[i].name,50) && id == modules[i].id)
	    {
		return modules[i].eth;
	    }
    }
    return NULL;
}

int add_eth(char * name, int id,struct eth_dev * eth)
{
    int i;
    for(i=0;i<20;i++)
    {
	if(modules[i].eth==NULL)
	{
//	    printk("%s ajouté en position %d\n",name,i);
	    modules[i].eth=eth;
	    strcpy(modules[i].name,name);
	    modules[i].id=id;
	    return 0;
	}
    }
    return -1;
}
