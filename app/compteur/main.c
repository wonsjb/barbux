#include "console.h"



int main()
{
  while(1)
    {
      int i;
      for(i = 0; i < 5000; i++)
	{
	  printf("%d\n", i);
	  sleep(1);
	  if(getchar(0) == 'q') quit();
	}
    }
  return 0;
}
