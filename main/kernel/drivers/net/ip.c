/* $Id: ip.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <ip.h>
#include <net.h>
#include <arp.h>
#include <file.h>
#include <process.h>
#include <stdio.h>
#include <string.h>
#include <kalloc.h>
#include <barbux.h>
#include <devfs.h>
#include <socket.h>
#include <tcp.h>
#include <udp.h>
#include <icmp.h>

// Pile des appels IP
struct demande_ip
{
  struct ip_dev * dev;
  int taille;
  unsigned char * buf;
  int protocole;
  unsigned int ip;
};

static int pid_gestion_ip;
static int pid_gestion_ip_recv;
static file file_ip;
static file file_ip_recv;

struct ip_recv
{
    struct eth_dev * hdev;
    unsigned char* buf;
};

/*static unsigned short cksum(unsigned short * addr, int len) 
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

static unsigned char * buffer_ip;

int is_ip(unsigned char* buf)
{
    return (buf[16]==0x08 && buf[17]==0x00);
}

int taille_ip(unsigned char* buf)
{
    unsigned short i;
    i = (buf[20]<<8) + buf[20];
    i += 6+6+2+4;
    return i;
}

int compare_str_int(unsigned char * ip1, unsigned int ip2)
{
    unsigned int i;
    i=get_ip_int((int)ip1[0],(int)ip1[1],(int)ip1[2],(int)ip1[3]);
    return (i==ip2);
}

unsigned int ip_str_to_int(unsigned char * ip)
{
    unsigned int i;
    i=get_ip_int((int)ip[0],(int)ip[1],(int)ip[2],(int)ip[3]);
    return i;
}

int is_attached(struct eth_dev * dev,int ip)
{
    // TODO:gerer les multiple ip par eth
    if (dev->ip->ip == ip) return 1;
    else return 0;
}

struct ip_dev * get_device(struct eth_dev * dev,int ip)
{
    return dev->ip;
}
    
int add_dev_to_ip(struct eth_dev * hdev,struct ip_dev * idev)
{
    hdev->ip = idev;
    idev->eth = hdev;
    return 0;
}

static struct ip_dev * _vil_hack;

struct ip_dev * get_ip_dev(unsigned int ip)
{
    //TODO : regarder dans la liste des interfaces reseaux, laquelle corespond à l'ip
    return _vil_hack;
}

struct ip_dev * ip_create(unsigned int ip, char * name)
{
    struct ip_dev * dev;
    dev=(struct ip_dev*) kalloc(sizeof(struct ip_dev));
    dev->ip=ip;
    strncpy(dev->name,name,49);
    // Vil Hack
    if(ip!=get_ip_int(127,0,0,1))
    {
	_vil_hack=dev;
//	printk("vil hack\n");
    }
    return dev;
}

int ip_destroy(struct ip_dev * device)
{
    kfree(device);
    return 0;
}

int routage_ip(unsigned char * buf, struct eth_dev * hdev)
{
    return 0;
}

int ip_new(struct eth_dev * hdev, unsigned char* buf)
{
    unsigned short taille;
    unsigned short taille_ip;
    unsigned short csav, csap;
    struct paquet_ip * buf_ip = (struct paquet_ip *)buf;
    unsigned int ip_source, ip_dest;
    struct ip_dev * dev;
    ip_source = buf_ip->ip_source;
    ip_dest=buf_ip->ip_dest;

    taille = res_to_intel(buf_ip->lg_totale);
    taille_ip = (unsigned short) buf_ip->lg_entete;

    csav = buf_ip->checksum;
    buf_ip->checksum=0;
    csap = ip_fast_csum(buf,taille_ip);

    if (csap != csav) return 0;
    
    //csap = buf_ip->checksum;

// printk("checksum reçut :%x  calculé :%x longueur:%d\n",csav,csap,taille_ip);
// printk("%x %x %d\n",buf_ip->lg_entete,buf_ip->version,sizeof(struct paquet_ip));
    //printk("ip_source : %x hdev: %x\n",ip_source,hdev->ip);
    if(is_attached(hdev,ip_dest)==1)
    {
	dev=get_device(hdev,ip_dest);
        switch(buf_ip->protocole)
	{
	    case ICMP_PROTOCOL:
	      new_icmp(buf + taille_ip*4, taille - taille_ip*4, dev, buf_ip->ip_source);
	    break;
	    case TCP_PROTOCOL:
		new_tcp(buf + taille_ip*4, taille - taille_ip*4);
	    break;
	    case UDP_PROTOCOL:
		new_udp(buf + taille_ip*4, taille - taille_ip*4,dev,buf_ip->ip_source);
	    break;
	}
    } else
    {
	routage_ip(buf,hdev);
    }
    return 0;
}




#define MAX(a,b) ((a>b)?a:b)
#define MIN(a,b) ((a<b)?a:b)

static struct adresse_mac mac_hack = {0xfe,0xfd,0,0,0,0};

int send_over_ip(struct ip_dev * dev,int taille, unsigned char * buf, int protocole, unsigned int ip)
{
    struct paquet_ip tmp;
//    static unsigned short i=200;
    struct adresse_mac mac;

    tmp.version = 4;
    tmp.lg_entete = 5;
    tmp.type = 0;
    tmp.lg_totale = res_to_intel(MIN(1000,taille)+sizeof(struct paquet_ip));
    tmp.id = 0;
    tmp.frag = 0x0040;
    tmp.ttl = 200;
    tmp.protocole = (unsigned char) protocole;
    tmp.checksum = 0;
    tmp.ip_source = dev->ip;
    tmp.ip_dest = ip; // get_ip_int(192,168,16,10);
    
    tmp.checksum = ip_fast_csum((unsigned char *)&tmp,tmp.lg_entete);

    memcpy(buffer_ip, &tmp, sizeof(struct paquet_ip));
    memcpy(buffer_ip+sizeof(struct paquet_ip),buf, 0x0800);
    mac = ip2mac(ip,dev->eth);
    
    send_paquet(dev->eth,buffer_ip, MIN(1000,taille)+sizeof(struct paquet_ip),mac_hack,0x0800);
    return MIN(1000,taille);
}

int add_to_ip(struct ip_dev * dev,int taille, unsigned char * buf, int protocole, unsigned int ip)
{
  struct demande_ip * demande;
  demande = (struct demande_ip *) kalloc(sizeof(struct demande_ip));
  demande->dev = dev;
  demande->taille = taille;
  demande->buf = kalloc(taille);
  memcpy(demande->buf, buf, taille*sizeof(char));
  demande->protocole = protocole;
  demande->ip = ip;
  enfiler(demande, file_ip);
  wake(pid_gestion_ip);
  return 0;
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

static unsigned char ** _ip_buffer;
static char * _state_ip_buffer;
static struct ip_recv * _ip_recv;
static int _nb_ip_buffer;

#define IP_FREE 0
#define IP_USED 1

int init_ip_buffer(int nb)
{
    int i;
    _ip_buffer=(unsigned char **) kalloc(nb*sizeof(char*));
    _nb_ip_buffer = nb;
    _state_ip_buffer = (char *) kalloc(nb*sizeof(char));
    _ip_recv = (struct ip_recv *) kalloc(nb*sizeof(struct ip_recv));

    for(i=0;i<nb;i++)
    {
	_ip_buffer[i]=(unsigned char *) kalloc(0x10000);
	_state_ip_buffer[i]=IP_FREE;
    }
    return 0;
}
	
    
    

unsigned char * get_ip_buffer(struct ip_recv ** str)
{
    int i;
    for(i=0;i<_nb_ip_buffer;i++)
    {
	if (_state_ip_buffer[i]==IP_FREE)
	{
	    _state_ip_buffer[i]=IP_USED;
	    *str = &(_ip_recv[i]);
	    return _ip_buffer[i];
	}
    }
    return NULL;
}

int free_ip_buffer(unsigned char* buff)
{
    int i;
    for(i=0;i<_nb_ip_buffer;i++)
    {
	if (_ip_buffer[i]==buff)
	{
	    _state_ip_buffer[i]=IP_FREE;
	    return 0;
	}
    }
    return -1;
}

void gestion_ip_recv()
{
    struct ip_recv * recv;
    while(1)
    {
	recv=(struct ip_recv *) file_read(file_ip_recv);
	ip_new(recv->hdev, recv->buf);
	free_ip_buffer(recv->buf);
    }
}

int ip_new_safe(struct eth_dev * hdev, unsigned char* buf)
{
    struct ip_recv * recv;
    unsigned char * buff;

    buff = get_ip_buffer(&recv);

    if(buff == NULL) return 0;   // plus de place? c pe un flood, on ignore ...

    recv->hdev=hdev;

    memcpy(buff,buf,0x10000);

    recv->buf = buff;

    file_write(file_ip_recv,recv);

    return 0;
}
   
int open_ip(int param,struct process * p,int type)
{
    int i;

    i=socket_create(type, /*(struct ip_dev *)*/ (unsigned short) param);
    
    return i;
}
    
int do_add_ip(char * namedev, char * nameip, int id, unsigned int ip)
{
    int j;
    struct eth_dev * eth;
    struct ip_dev * ipd;

    eth = get_eth_by_name(namedev,id);

    if(eth==NULL) 
    {
	printk("net.c : device %s not found\n",namedev);
	return -1;
    }
    
    ipd = ip_create(ip,nameip); 
    j=add_dev_to_ip(eth,ipd);
    devfs_register(nameip,open_ip,(int) ipd);
    return j;
}
    
    
    

void gestion_ip()
{
  struct demande_ip * demande;
  while(1)
    {
      current->state = UNINTERRUPTIBLE;
      while (file_vide(file_ip))
	{
	  go_to_sleep(0);
	}

      // Il y a quelque chose dans la file IP, envoyons tout ça
      current->state = UNINTERRUPTIBLE;
      demande = dernier(file_ip);
      defiler(file_ip);
      current->state=RUNNING;
      send_over_ip(demande->dev, demande->taille, demande->buf, demande->protocole, demande->ip);
      current->state=UNINTERRUPTIBLE;
      kfree(demande->buf);
      kfree(demande);
      current->state=RUNNING;
    }
}

int init_ip()
{
    char * stack,*stack2;
    buffer_ip=kalloc(0x2000);
  //  printk("buffer_ip: %x\n", buffer_ip);
    // A FAIRE : trouver le bug du kalloc: ça foire pour *4
    stack = (char*) kalloc(4096*4);
    stack2 = (char*) kalloc(4096*4);
    file_ip = creer_file(ONE_READ,0);
    file_ip_recv = creer_file(ONE_READ,0);
    init_ip_buffer(50);  // avec 50 buffers ip, ya de quois voir venir ...
    
    //printk("stack: %x\n", stack);
  //  printk("Je suis sorti\n");

    if (buffer_ip==0) goto nomem;
    if(stack == 0) goto nomem;

    pid_gestion_ip = kernel_thread(gestion_ip, stack+4090*4);
    pid_gestion_ip_recv = kernel_thread(gestion_ip_recv, stack2+4090*4);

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
    kfree(buffer_ip);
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
