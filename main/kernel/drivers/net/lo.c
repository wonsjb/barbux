/* $Id: lo.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <process.h>
#include <io.h>
#include <net.h>
#include <barbux.h>

static int lo_block_output(struct eth_dev * dev, int count,const unsigned char *buf)
{
    decode_paquet(dev,(unsigned char *) buf, count);

    return 0;
}


void init_lo(struct eth_dev * dev)
{
   
    printk("Configuring localhost net device\n");
    dev->write = lo_block_output;
    dev->mac.a0=0;
    dev->mac.a1=0;
    dev->mac.a2=0;
    dev->mac.a3=0;
    dev->mac.a4=0;
    dev->mac.a5=0;
}
