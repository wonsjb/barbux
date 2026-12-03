/* $Id: arp.c,v 1.3 2006/09/11 18:06:22 barbux Exp $ */

#include <ip.h>
#include <net.h>
#include <file.h>
#include <process.h>
#include <stdio.h>
#include <string.h>
#include <kalloc.h>
#include <interrupt.h>

#define ARP_PROTOCOL 0x0806

#define MAT_ETHERNET 0x0100
#define TYPE_IP 0x0008
#define LONG_MAC 6
#define LONG_IP 4
#define REQUETE 0x0100
#define REPONSE 0x0200

#define IP2ARP 1
#define ARP2IP 2
#define SEND_REQUEST 3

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

struct demande_arp
{
    int demande;
    unsigned int ip;
    unsigned int ip2;
    int pid;
    struct eth_dev * dev;
    struct adresse_mac mac;
};

struct demande_arp_logique
{
    int pid;
    unsigned int ip;
    struct demande_arp_logique * next;
};

struct arp_entry
{
    unsigned int ip;
    unsigned long time;
    unsigned int timeout;
    int last_pid;
    
    struct adresse_mac mac;
};

static struct adresse_mac broadcast = {0xff,0xff,0xff,0xff,0xff,0xff};

static int pid_gestion_arp;
static file file_arp;
static struct arp_entry * table_arp;
static int taille_table;

static struct demande_arp_logique * liste_attente;

static int add_to_liste(struct demande_arp_logique * dem);
static int remove_from_liste(struct demande_arp_logique * dem);
static int wake_from_ip(unsigned int ip);


static int who_has(unsigned int ip, struct eth_dev * dev);

static struct arp_entry * get_oldest()
{
    int i;
    unsigned long old=0xFFFFFFFF;
    struct arp_entry * ptr;
    struct arp_entry * ptr_old = table_arp;
    for(i=0;i<taille_table;i++)
    {
	ptr = &table_arp[i];
	if(ptr->time>jiffies) ptr->time = 0;
	if(ptr->time < old) 
	{
	    old = ptr->time;
	    ptr_old = ptr;
	}
    }
    return ptr_old;
}
	
static struct arp_entry * get_by_ip(unsigned int ip)
{
    int i;
    struct arp_entry * ptr;
    for(i=0;i<taille_table;i++)
    {
	ptr = &table_arp[i];
	if(ptr->ip == ip) return ptr;
    }
    return NULL;
}

static int put_in_table(unsigned int ip,struct adresse_mac mac, unsigned int timeout)
{
    struct arp_entry * ptr;
    ptr = get_by_ip(ip);
    if (ptr!=NULL)
    {
	ptr->mac = mac;
	ptr->time = jiffies;
	ptr->timeout = timeout;
	return 0;
    } else
    {
	ptr = get_oldest();
	ptr->mac = mac;
	ptr->time = jiffies;
	ptr->timeout = timeout;
	ptr->ip = ip;
	return 0;
    }
}

struct adresse_mac ip2mac(unsigned int ip,struct eth_dev * dev)
{
    struct arp_entry * arp;
    struct adresse_mac res;
    unsigned long flags;
    struct demande_arp_logique * dem;

    if (dev == NULL || dev->ip == NULL)
        return broadcast;

    dem = (struct demande_arp_logique *) kalloc(sizeof (struct demande_arp_logique));
    if (dem == NULL)
        return broadcast;

    dem->pid = current->pid;
    dem->ip = ip;
    dem->next = NULL;

    add_to_liste(dem);

    flags = irq_disable();
    while((arp = get_by_ip(ip))==NULL)
    {
        irq_restore(flags);
        who_has(ip, dev);
        go_to_sleep(1000);
        flags = irq_disable();
    }
    res = arp->mac;
    irq_restore(flags);

    remove_from_liste(dem);
    kfree(dem);

    return res;
}



int is_arp(unsigned char* buf)
{
    return (buf[16]==0x08 && buf[17]==0x06);
}

int taille_arp(unsigned char* buf)
{
    return sizeof(struct paquet_arp);
}

int arp_new(struct eth_dev * dev,unsigned char* buf)
{
  struct paquet_arp * ptr;
    struct demande_arp * ptr2;
//    int i;
//    printk("buf: %x\n", buf);
    ptr=(struct paquet_arp *)buf;
//    printk("rep:%d\n", ptr->req_rep);
//    printk("paquet arp !!!\n");

    if (file_arp == NULL)
        return 0;

    if(ptr->req_rep==REQUETE)
    {
        ptr2 = (struct demande_arp *)kalloc(sizeof(struct demande_arp));
        if (ptr2 == NULL) return 0;
        ptr2->demande = ARP2IP;
        ptr2->ip = ip_str_to_int(ptr->ip_dest);
        ptr2->mac = ptr->mac_src;
        ptr2->dev = dev;
        ptr2->ip2 = ip_str_to_int(ptr->ip_src);
        if (enfiler(ptr2, file_arp) != 0) kfree(ptr2);
        else wake(pid_gestion_arp);
    }

    if(ptr->req_rep==REPONSE)
    {
        ptr2 = (struct demande_arp *)kalloc(sizeof(struct demande_arp));
        if (ptr2 == NULL) return 0;
        ptr2->demande = IP2ARP;
        ptr2->ip = ip_str_to_int(ptr->ip_src);
        ptr2->mac = ptr->mac_src;
        ptr2->dev = dev;
        if (enfiler(ptr2, file_arp) != 0) kfree(ptr2);
        else wake(pid_gestion_arp);
    }
    

    
    return 0;
}


void gestion_arp()
{
    struct demande_arp * demande;
    unsigned long flags;

    while(1)
    {
        flags = irq_disable();
        while (file_vide(file_arp))
        {
            go_to_sleep(0);  // no timeout
        }

        demande = dernier(file_arp);
        defiler(file_arp);
        irq_restore(flags);

        if (demande->demande == ARP2IP)
        {
            if (demande->dev != NULL && demande->dev->ip != NULL &&
                demande->ip == demande->dev->ip->ip)
            {
                struct paquet_arp arp;
                arp.materiel = MAT_ETHERNET;
                arp.type = TYPE_IP;
                arp.long_mac = LONG_MAC;
                arp.long_protocol=LONG_IP;
                arp.req_rep = REPONSE;
                arp.mac_src=demande->dev->mac;
                memcpy(&arp.ip_src,&demande->dev->ip->ip,4);
                arp.mac_dest=demande->mac;
                memcpy(&arp.ip_dest,&(demande->ip2),4);

                send_paquet(demande->dev,(unsigned char *) &arp,sizeof(struct paquet_arp),demande->mac,ARP_PROTOCOL);
            }
        }

        if(demande->demande == IP2ARP)
        {
            flags = irq_disable();
            put_in_table(demande->ip, demande->mac, jiffies + HZ*60*2);
            irq_restore(flags);
            wake_from_ip(demande->ip);
            // on mémorise le resultat pour 2 minutes
        }

        kfree(demande);
    }
}

static int who_has(unsigned int ip, struct eth_dev * dev)
{
    struct paquet_arp arp;
    if (dev == NULL || dev->ip == NULL)
        return -1;
    arp.materiel = MAT_ETHERNET;
    arp.type = TYPE_IP;
    arp.long_mac = LONG_MAC;
    arp.long_protocol=LONG_IP;
    arp.req_rep = REQUETE;
    arp.mac_src = dev->mac;
    memcpy(&arp.ip_src,&dev->ip->ip,4);
    memcpy(&arp.ip_dest,&ip,4);
    send_paquet(dev,(unsigned char *) &arp,sizeof(struct paquet_arp),broadcast,ARP_PROTOCOL);
    return 0;
}
 

static int add_to_liste(struct demande_arp_logique * dem)
{
    unsigned long flags = irq_disable();
    struct demande_arp_logique * liste = liste_attente;
    if (liste == NULL)
    { 
        liste_attente = dem;
        dem->next=NULL;
    } else
    {
        while(liste->next!=NULL) liste=liste->next;
        liste->next=dem;
        dem->next=NULL;
    }
    irq_restore(flags);
    return 0;
}

static int remove_from_liste(struct demande_arp_logique * dem)
{
    unsigned long flags = irq_disable();
    struct demande_arp_logique * liste = liste_attente;
    int ret = 1;
    if (liste == NULL)
    {
        ret = 1;
    }
    else if (liste == dem)
    {
        liste_attente = liste->next;
        ret = 0;
    }
    else
    {
        while(liste->next!=NULL && liste->next!=dem) liste=liste->next;
        if (liste->next!=NULL)
        {
            liste->next=liste->next->next;
            ret = 0;
        }
    }
    irq_restore(flags);
    return ret;
}

struct demande_arp_logique * get_from_pid(int pid)
{
    struct demande_arp_logique * liste = liste_attente;
    if (liste == NULL)
    {
	return NULL;
    } else
    {
	while(liste->next!=NULL && liste->pid!=pid) liste=liste->next;
	if (liste->pid==pid) return liste;
	return NULL;
    }
}

static int wake_from_ip(unsigned int ip)
{
    unsigned long flags = irq_disable();
    struct demande_arp_logique * liste = liste_attente;
    while(liste!=NULL)
    {
        if(liste->ip == ip ) wake(liste->pid);
        liste = liste->next;
    }
    irq_restore(flags);
    return 0;
}

int init_arp()
{
    table_arp = kalloc(100 * sizeof(struct arp_entry));
    if (table_arp == NULL) return -1;
    taille_table = 100;
    memset(table_arp, 0, 100*sizeof(struct arp_entry));

    liste_attente = NULL;
    file_arp = creer_file(ONE_READ,0);
    if (file_arp == NULL) {
        kfree(table_arp);
        return -1;
    }

    pid_gestion_arp=kernel_thread(gestion_arp);
    return 0;
}

int kill_arp()
{
    return 0;
}


