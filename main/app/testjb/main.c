#include "console.h"
#include "file.h"
#include "string.h"

char * buffer = "bonjour les gens\n";

int main()
{
  int i;
  char c;
  char d='+';

  writef(1,buffer,strlen(buffer));
  
  for(i=0;i<10;i++)
  {
      readf(0,&c,1);
      writef(1,&c,1);
  }
  
  return 0;
}
