#include<process.h>
#include<io.h>
#include<net.h>


static void lo_block_output(struct eth_dev * dev, int count,const unsigned char *buf)
{

}


void init_lo(struct eth_dev * dev)
{
    
    dev->write = lo_block_output;

}
