// Gestion du réseau

#include "../include/net.h"

#ifdef FAKE
#error "Ne peut être compilé avec l'option FAKE"
#endif

// Ecrit un paquet Raw
int netraw(int ip, char * data, int length)
{
  return sys_netraw(ip, data, length);
}

int socket(int type, unsigned short port)
{
    return sys_socket(type, port);
}
