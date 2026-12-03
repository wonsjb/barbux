/* $Id: tcp.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <ip.h>
#include <tcp.h>
#include <barbux.h>

// fonction de callback appelée par le noyeau quand un paquet tcp est arrivé
int new_tcp(unsigned char * buf, int taille)
{
    printk("paquet tcp\n");
    return 0;
}

int init_tcp()
{
    return 0;
}

int kill_tcp()
{
    return 0;
}
