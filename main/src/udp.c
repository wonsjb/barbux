#include<ip.h>


// fonction de callback appelée par le noyeau quand un paquet udp est arrivé
int new_udp(unsigned char * buf, int taille)
{
    printk("paquet udp\n");
    return 0;
}

int init_udp()
{
    return 0;
}

int kill_udp()
{
    return 0;
}
