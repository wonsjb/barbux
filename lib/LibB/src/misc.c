#include "../include/misc.h"

#ifdef FAKE
#error "Ne peut être compilé avec l'option FAKE"
#endif


// Renvoie le temps utilisé par un process
int gettime()
{
  sys_gettime();
}

// Renvoie le nombre de secondes écoulées depuis le démarrage de la machine
int uptime()
{
  sys_uptime();
}

