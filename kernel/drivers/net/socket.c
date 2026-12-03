/* $Id: socket.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <socket.h>
#include <process.h>
#include <ip.h>
#include <udp.h>
#include <kalloc.h>
#include <string.h>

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
    if (current->fichier[i] == NULL)
    {
        return -1;
    }
    memset(current->fichier[i], 0, sizeof(struct fichier));
    current->fichier[i]->nb=i;
    current->fichier[i]->owner=current;


    switch(type)
    {
	case UDP:
	    open_sock_udp(current->fichier[i], port);

	    return i;
	    

	    break;
	default:
	    kfree(current->fichier[i]);
	    current->fichier[i] = NULL;
	    return -1;
    }
}
