#include <stdio.h>
#include "console.h"
#include "file.h"
#include "string.h"


int main()
{
  int i;
  char c;
  char d='+';

  printf("coucou les gens\n\n\n");
  printf("%d %d %d\n",fileno(stdin),fileno(stdout),fileno(stderr));
  fprintf(stdin,"test1\n");
  fprintf(stdout,"test2\n");
  fprintf(stderr,"test3\n");
  
  
  yyparse();

  
  return 0;
}
