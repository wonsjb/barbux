#include<ip.h>

/*unsigned short icmpcksum(unsigned short * addr, int len) 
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
// fonction de callback appelée par le noyeau quand un paquet icmp est arrivé
int new_icmp(unsigned char * buf, int taille)
{
  if(taille < 8)
    {
      // Paquet daubé
    }
  else
    {
      // Lisons les infos...
      unsigned short chksum;
      memcpy(&chksum, &buf[2], 2*sizeof(char));
      buf[2] = 0;
      buf[3] = 0;
      printk("%d\n", res_to_intel(chksum));//, cksum(buf, taille));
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


