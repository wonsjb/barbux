#include "console.h"
#include "file.h"
#include "string.h"
#include <net.h>

char * buffer = "bonjour les gens\n";
char * buffer2 = "petite réponse bien cosy pour une requete udp...\n";

int main()
{
  int i;
  char c;
  char d='+';
  char * p = 0x123456;
  unsigned short port,j; 
  unsigned int ip;
  char bbuf[500];
  char buf3[50];

  struct paquet_udp * paquet = malloc(sizeof(struct paquet_udp) + 0x1000);


  
  write(1,buffer,strlen(buffer));
  
 
  i=socket(UDP,5556);

  read(i,paquet,sizeof(struct paquet_udp) + 0x1000);

  port=paquet->port;
  ip = paquet->ip;
  printf("j'ai lu : %s de %s, port %d\n",paquet->data,inet_ntoa(paquet->ip,buf3),paquet->port);

//  read(0,&c,1);

  
  

    strcopy(paquet->data,buffer2);
  
    paquet->taille=strlen(buffer2)+1;
    write(i,paquet,strlen(buffer2)+1);
//  read(0,&c,1);
/* 
  for(j=0;j<0xffff;j++)
  {
    paquet->taille=j;
    printf("test de %d\n",j);
    write(i,paquet,strlen(buffer2));
  }
*/  
  return 0;
}
