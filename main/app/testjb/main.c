#include "console.h"
#include "file.h"
#include "string.h"
#include <net.h>

char * buffer = "bonjour les gens\n";

int main()
{
  int i;
  char c;
  char d='+';

  struct paquet_udp * paquet = malloc(sizeof(struct paquet_udp) + 0x1000);

  write(1,buffer,strlen(buffer));
  
 
  i=socket(UDP,5556);

  read(i,paquet,sizeof(struct paquet_udp) + 0x1000);

  printf("j'ai lu : %s de %x, port %d\n",paquet->data,paquet->ip,paquet->port);

  read(0,&c,1);
  
  return 0;
}
