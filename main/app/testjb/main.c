#include "console.h"
#include "file.h"
#include "string.h"

char * buffer = "bonjour les gens\n";

int main()
{
  int i;
  char c;
  char d='+';

  write(1,buffer,strlen(buffer));
  
  malloc(8000);

  write(1,buffer,strlen(buffer));

  for(i=0;i<10;i++)
  {
      read(0,&c,1);
      write(1,&c,1);
  }
  
  return 0;
}
