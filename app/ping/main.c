#include "console.h"
#include "file.h"
#include "string.h"
#include "net.h"

char * buffer = "Ping...\n";

int main()
{
  //writef(1,buffer,strlen(buffer));

  netraw(0, buffer, 5);
  
  return 0;
}
