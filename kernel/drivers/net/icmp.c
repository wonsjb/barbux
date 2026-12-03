/* $Id: icmp.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <ip.h>
#include <string.h>
#include <barbux.h>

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

// fonction de callback appelée par le noyeau quand un paquet icmp est arrivé
int new_icmp(unsigned char * buf, int taille, struct ip_dev * dev, int ipsource)
{
  if(taille < 8)
    {
      // Paquet daubé
    }
  else
    {
      // Let's read the information
      char type = buf[0];
  //    char code = buf[1];
      short chks = 0;
      short ck;
      memcpy(&chks, &buf[2], 2*sizeof(char));
      // Put the checksum at 0, to recompute the checksum
      buf[2] = 0;
      buf[3] = 0;
      if(chks == cksum((unsigned short *)buf, taille))
	{
	  switch(type)
	    {
	    case 8:
	      buf[0] = 0;
	      ck = cksum((unsigned short *)buf, taille);
	      memcpy(&buf[2], &ck, 2*sizeof(char));
	      add_to_ip(dev, taille, buf, ICMP_PROTOCOL, ipsource);
	      break;
	    case 0:
	      printk("Echo reply\n");
	      break;
	    default:
	      printk("Other ICMP message\n");
	    }
	}
      }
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


