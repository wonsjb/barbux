
#ifndef __BARBUX_SOCKET_HEADER_FILE
#define __BARBUX_SOCKET_HEADER_FILE

#include <ip.h>

// types 
#define UDP 10
#define TCP_CLIENT 11
#define TCP_SERVEUR 12

int socket_create(int type, unsigned short port);

#endif

