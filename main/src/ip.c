#include<ip.h>
#include<net.h>

static unsigned char * buffer_ip;

int is_ip(unsigned char* buf)
{
    return (buf[16]==0x08 && buf[17]==0x00);
}

int taille_ip(unsigned char* buf)
{
    unsigned short i;
    i = buf[20]<<8 + buf[20];
    i += 6+6+2+4;
    return i;
}

int ip_new(unsigned char* buf)
{
    unsigned short taille;
    unsigned short taille_ip;
    struct paquet_ip * buf_ip = buf;
    printk("paquet ip\n");

    taille = res_to_intel(buf_ip->lg_totale);
    taille_ip = (short) buf_ip->lg_entete;

    switch(buf_ip->protocole)
    {
	case ICMP_PROTOCOL:
	    new_icmp(buf + taille_ip, taille - taille_ip);
	    break;
	case TCP_PROTOCOL:
	    new_tcp(buf + taille_ip, taille - taille_ip);
	    break;
	case UDP_PROTOCOL:
	    new_udp(buf + taille_ip, taille - taille_ip);
	    break;
    }			
    return 0;
}


int send_over_ip(int taille, unsigned char * buf, int protocole, unsigned int ip)
{
    struct paquet_ip tmp;

    
    return taille;
}

unsigned int get_ip_int(int ip0, int ip1, int ip2, int ip3)
{
    unsigned int i;
    unsigned char * prt;
    prt = (unsigned char *) &i;
    prt[0]=(unsigned char)ip0&0xff;
    prt[1]=(unsigned char)ip1&0xff;
    prt[2]=(unsigned char)ip2&0xff;
    prt[3]=(unsigned char)ip3&0xff;
    return i;
}

unsigned int get_ip_str(char * ip)
{
    unsigned int i;

    // a faire : impléméntation de cette fonction
    
    return i;
}

int init_ip()
{
    buffer_ip=kalloc(0x10000);

    if (buffer_ip==0) goto nomem;

    if (init_tcp()<0) goto notcp;
    if (init_udp()<0) goto noudp;
    if (init_icmp()<0) goto noicmp;
    
    return 0;

noicmp:
    kill_icmp();
noudp:
    kill_udp();
notcp:
    kill_tcp();
nomem:

    return -1;
}

int kill_ip()
{
    kfree(buffer_ip);
    
    kill_icmp();
    kill_udp();
    kill_tcp();

    
    return 0;
}
