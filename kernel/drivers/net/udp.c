/* $Id: udp.c,v 1.5 2006/11/11 16:50:43 rmp91 Exp $ */

#include <ip.h>
#include <process.h>
#include <udp.h>
#include <stdio.h>
#include <string.h>
#include <kalloc.h>
#include <barbux.h>
#include <features.h>
#include <interrupt.h>
/*
static unsigned short cksum(unsigned short * addr, int len)
{
    int nleft = len;
    int sum = 0;
    unsigned short *w = addr;
    unsigned short answer = 0;

    while (nleft >1)
    {
        sum = sum + *w++;
        nleft = nleft - 2;
    }

    if (nleft == 1)
    {
        *(unsigned char *) (&answer) = * (unsigned char *) w;
        sum = sum + answer;
    }

    sum = (sum >> 16) + (sum & 0xffff);
    sum = sum + (sum >> 16);
    answer = ~sum;

    return answer;
}
*/

static inline unsigned short ip_fast_csum(unsigned char * iph,unsigned int ihl)
{
        unsigned int sum;
    
        __asm__ __volatile__(
            "movl (%1), %0      ;\n"
            "subl $4, %2        ;\n"
            "jbe 2f             ;\n"
            "addl 4(%1), %0     ;\n"
            "adcl 8(%1), %0     ;\n"
            "adcl 12(%1), %0    ;\n"
"1:         adcl 16(%1), %0     ;\n"
            "lea 4(%1), %1      ;\n"
            "decl %2            ;\n"
            "jne 1b             ;\n"
            "adcl $0, %0        ;\n"
            "movl %0, %2        ;\n"
            "shrl $16, %0       ;\n"
            "addw %w2, %w0      ;\n"
            "adcl $0, %0        ;\n"
            "notl %0            ;\n"
"2:                             ;\n"
        /* Since the input registers which are loaded with iph and ipl
           are modified, we must also specify them as outputs, or gcc
           will assume they contain their original values. */
        : "=r" (sum), "=r" (iph), "=r" (ihl)
        : "1" (iph), "2" (ihl));
        return(sum);
}

static unsigned short htons(unsigned short port)
{
    unsigned short p;
    p=(((port&0xff)<<8)&0xff00)|(((port&0xff00)>>8)&0xff);
    return p;
}

void udp_dump(char * buffer)
{
    struct entete_udp * buf;
    buf = (struct entete_udp *) buffer;
    printk("Paquet udp: from %d to %d, taille %d ck %d\n",htons(buf->port_source),htons(buf->port_dest),htons(buf->longueur),htons(buf->checksum));
}

static struct udp_request * list_udp_request;

int init_list_udp_request()
{
    list_udp_request=NULL;

    /* FIXME: unused return value */
    return 0;
}

int add_udp_request(struct udp_request * token)
{
    unsigned long flags = irq_disable();
    token->next = list_udp_request;
    list_udp_request = token;
    irq_restore(flags);
    return 0;
}

int remove_udp_request(struct udp_request * token)
{
    unsigned long flags = irq_disable();
    struct udp_request * tmp = list_udp_request;
    struct udp_request * tmp2 = NULL;
    while(tmp!=NULL)
    {
	if (tmp==token)
	{
	    if(tmp2==NULL)
		list_udp_request = tmp->next;
	    else
		tmp2->next = tmp->next;
	    irq_restore(flags);
	    return 0;
	}
	tmp2=tmp;
	tmp = tmp->next;
    }
    irq_restore(flags);
    return -1;
}

static struct udp_request * get_udp_request(unsigned short port)
{
    struct udp_request * tmp = list_udp_request;
    while(tmp!=NULL)
    {
	if (tmp->port==port)
	{
	    return tmp;
	}
	tmp = tmp->next;
    }
    return NULL;
}

static int nb_udp_drop;

// fonction de callback appelée par le noyeau quand un paquet udp est arrivé
int new_udp(unsigned char * buf, int taille,struct ip_dev * dev, unsigned int ipsource)
{
    struct entete_udp * entete;
    struct udp_request * req;
    struct paquet_udp * paquet;
    unsigned short av;
//    unsigned short ap;
  //  struct udp_cksum * ck;
    unsigned char * ck;
//    printk("paquet udp\n");

    ck = (buf-8);
    
    entete = (struct entete_udp *) buf;

    av = entete->checksum;
    (void)av;
    (void)ck;
    entete->checksum = 0;
/*
    ck.ip_source = ipsource;
    ck.ip_dest = dev->ip;
    ck.zero = 0;
    ck.proto = 17;
    ck.taille = htons(htons(entete->longueur));
    ck.port_source =  entete->port_source;
    ck.port_dest =  entete->port_dest;
    ck.longueur =  entete->longueur;
    ck.checksum =  entete->checksum;
*/ 
    
    
    
//    printk("ip : %x %x %d %d %d %d %d %d %d \n",ck.ip_source,ck.ip_dest,ck.zero,ck.proto,htons(ck.taille),htons(ck.port_source),htons(ck.port_dest),htons(ck.longueur),ck.checksum);
    
//    ap = ip_fast_csum(ck,htons(entete->longueur)/4+2);
//    ap = cksum(&ck,htons(entete->longueur)+8);

//    printk("av = %x  ap = %x\n",av,ap);

//    printk("t %d from %d to %d cksum %x\n",htons(entete->longueur)-8,htons(entete->port_source),htons(entete->port_dest),entete->checksum);

    if (taille < 8)
        return -1;

    unsigned short ulen = htons(entete->longueur);
    if (ulen < 8 || ulen > taille)
        return -1;

    {
        unsigned long flags = irq_disable();
        req = get_udp_request(htons(entete->port_dest));
        if (req == NULL)
        {
            nb_udp_drop++;
            irq_restore(flags);
            printk("dropped ... (%d times)\n",nb_udp_drop);
            return -1;
        }

        paquet = (struct paquet_udp *) kalloc(sizeof(struct paquet_udp) + ulen - 8);
        if (paquet == NULL)
        {
            irq_restore(flags);
            return -1;
        }

        paquet->taille = ulen - 8;
        paquet->port = htons(entete->port_source);
        paquet->ip = ipsource;

        memcpy(paquet->data, buf + 8, ulen - 8);
        file_write(req->sock->file_udp, paquet);
        irq_restore(flags);
        return 0;
    }

//    printk("je vais writer");
    return 0;
}

int init_udp()
{
    nb_udp_drop=0;
    init_list_udp_request();
    return 0;
}

int kill_udp()
{
    return 0;
}

#define MIN(a,b) (((a)<(b))?(a):(b))

ssize_t read_udp(char * dest, ssize_t nb, struct fichier * fich)
{
    struct udp_socket * sock;
    struct paquet_udp * paquet;
    char rw_buffer[256];
    char * buf;
    int i,j,pos;
    sock = (struct udp_socket *) fich->data;

    paquet = file_read(sock->file_udp);
    if (paquet == NULL)
        return 0;

    i=MIN(nb, (int)(sizeof(struct paquet_udp) - 4 + paquet->taille));
    buf = (char *) paquet;
    pos=0;
    
    while(i>0)
    {
	j=MIN(i,256);
	memcpy(rw_buffer,buf+pos,j);
	set_cr3(mm_get_phys_cr3(current->space));
	memcpy(dest+pos,rw_buffer,j);
	get_system_cr3();
	i-=j;
	pos+=j;
    }

    kfree(paquet);
    return pos;
}

ssize_t write_udp(const char * dest, ssize_t nb, struct fichier * fich)
{
    struct udp_socket * sock;
    struct paquet_udp * paquet;
    char rw_buffer[256];
    unsigned char * buffer;
    struct entete_udp * entete;
    struct ip_dev * ipdev;

    unsigned short port,ck;
    unsigned int ip;
    int i,j,pos;

    if (nb < 0 || nb > (int)(0x10000 - sizeof(struct entete_udp)))
        return -1;

    paquet = (struct paquet_udp *) dest;

    sock = (struct udp_socket *) fich->data;
   
    set_cr3(mm_get_phys_cr3(current->space));
    port = htons(paquet->port);
    ip = paquet->ip;
    ck = paquet->taille;
    (void)ck;
    get_system_cr3();
    
    buffer = sock->buffer;

    entete = (struct entete_udp *) buffer;

    entete->port_source=htons(sock->request->port);
    entete->port_dest=port;
    entete->longueur=htons(nb+8);
    entete->checksum=0;
    
    i=nb;
    pos=0;
    while(i>0)
    {
	j=MIN(256,i);
	set_cr3(mm_get_phys_cr3(current->space));
	memcpy(rw_buffer,paquet->data+pos,j);
	get_system_cr3();
	memcpy(buffer + sizeof(struct entete_udp) + pos,rw_buffer,j);
	i-=j;
	pos+=j;
    }

    ipdev = get_ip_dev(ip);
    if (ipdev == NULL)
        return -1;
    send_over_ip(ipdev,nb+8,buffer, UDP_PROTOCOL, ip);
    return nb;
}

int close_udp(struct fichier * fich)
{
    struct udp_socket * sock;
    struct udp_request * req;

    sock = (struct udp_socket *) fich->data;
    
    req = sock->request;

    
    
    remove_udp_request(req);
    kfree(req);

    kfree(sock->buffer);
    
    destroy_file(sock->file_udp);
    kfree(sock);

    /* FIXME: unused return value */
    return 0;
}

int ioctl_udp(int call, void * param,struct fichier * fich)
{
/*    switch(call)
    {
	case SIOCINQ:
	    // *param = taille du prochain paquet dans la queue

	case SIOCOUTQ:
	    // *param = nombre d'octets dans la queue de sortie
    }*/

    /* FIXME: unused return value */
    return 0;
}

int open_sock_udp(struct fichier * fich,unsigned short port)
{
    struct udp_socket * sock;
    struct udp_request * req;
   // printk("requete UDP, port %d\n",port);
    sock = (struct udp_socket *) kalloc(sizeof(struct udp_socket));
    fich->read = read_udp;
    fich->write = write_udp;
    fich->close = close_udp;
    fich->ioctl = ioctl_udp;
    sock->file_udp = creer_file(ONE_READ,0);
    fich->data = sock;
    req = (struct udp_request *) kalloc(sizeof(struct udp_request));
    req->port=port;
    req->dev=NULL;
    req->sock = sock;
    sock->request=req;
    sock->buffer=kalloc(0x10000);
    add_udp_request(req);
    return 0;
}

