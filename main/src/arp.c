#include<net.h>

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

int arp_new(unsigned char* buf)
{
    printk("paquet arp !!!\n");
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
