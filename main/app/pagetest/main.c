#include "console.h"
#include "file.h"
#include "string.h"
#include "mem.h"


int main()
{
  int * endroit = 0x90000000;

  puts("Test d'allocation de mémoire\n");  

  while(1)
{
  printf("Page allouee en 0x%p: 0x%p\n", page_alloc(endroit), endroit);

  puts("On ecrit ici!!\n");

  *endroit = 0x7;

  printf("0x%p, 0x%x\n", endroit, *endroit);

  *endroit = 0x9;

  printf("0x%p, 0x%d", endroit, *endroit); 

      getchar(1);

endroit += 0x1000;
    }

  return 0;
}
