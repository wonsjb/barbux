#include "process.h"
#include "console.h"

int main()
{
  while(1)
    {
      exec("/floppy/shell", getconsole(), 1);
    }
}

