#include "process.h"

int main()
{
  while(1)
    {
	sleep(1);
	exec("/shell", 0, 1);
    }
}

