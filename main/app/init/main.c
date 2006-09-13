#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"
#include <ioctl.h>

extern FILE * yyin;

#define INITFILE "/floppy/etc/init.bs"

int main()
{

  printf("Barbux Init program\n");
 
  yyin = fopen(INITFILE,"r");
  
  printf("File opened\n");
  yyparse();

  
  return 0;
}
