#include "console.h"
#include "file.h"
#include "string.h"



int main()
{
  int i;
  printf("Test de couleurs\n");
  for(i=1; i < 255; i++)
    {
      printf("\033%cf", i);
    }
  
  return 0;
}
