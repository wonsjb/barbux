#include<ip.h>


// fonction de callback appelée par le noyeau quand un paquet icmp est arrivé
int new_icmp(unsigned char * buf, int taille)
{
    printk("paquet icmp\n");
    return 0;
}

int init_icmp()
{
    return 0;
}

int kill_icmp()
{
    return 0;
}
