#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

int main()
{
  int i;
  char c;
  char d='+';

  char * bss = 0x01003814;

  for(i=0;i<28;i++)
  {
      bss[i]=0;
  }
  
  printf("Calculatrice - Barbux\n\nEntrer un calcul :\n");
 
  ioctl(0,ECHO,NULL);
  
  yyparse();
  
  ioctl(0,NOECHO,NULL);

  
  return 0;
}
