#include <socket.h>
#include <process.h>
#include <ip.h>

int socket_create(int type, struct ip_dev * ip)
{
    int i,j;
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
	    open_sock_udp(current->fichier[i], ip);

	    return i;
	    

	    break;
	default:

	    return -1;
    }
}
