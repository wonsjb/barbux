/* $Id: icmp.h,v 1.1 2004/06/11 13:07:25 rmp91 Exp $ */

#ifndef __ICMP_H__
#define __ICMP_H__

int new_icmp(unsigned char * buf, int taille, struct ip_dev * dev, int ipsource);
int init_icmp (void);
int kill_icmp (void);

#endif	/* __ICMP_H__ */

