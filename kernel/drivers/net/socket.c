/* $Id: socket.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <socket.h>
#include <process.h>
#include <ip.h>
#include <udp.h>
#include <kalloc.h>

int socket_create(int type, unsigned short port)
{
    int i;
//    int j;
    i=get_first_libre(current->fichier);
    if(i==-1)
    {
        return -6;
    }
    current->fichier[i]=kalloc(sizeof(struct fichier));
    current->fichier[i]->nb=i;


    switch(type)
    {
	case UDP:
	    open_sock_udp(current->fichier[i], port);

	    return i;
	    

	    break;
	default:

	    return -1;
    }
}
