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

  
  printf("Calculatrice - Barbux\n\nEntrer un calcul :\n");
 
  ioctl(0,ECHO,NULL);
  
  yyparse();
  
  ioctl(0,NOECHO,NULL);

  
  return 0;
}
