// Gestion des process
#include "../include/process.h"

#ifdef FAKE
#error "Ne peut être compilé avec l'option FAKE"
#endif

// Exécute l'executable dans la console correspondante
int exec(char * file, int console, int block)
{
  return sys_exec(file, console, block);
}

// Termine proprement un processus
int quit()
{
  return sys_exit(0);
}

void exit(int ret)
{
    sys_exit(ret);
}

// Tue un processus. Seul uid0 peut tuer un process d'uid differente
int kill(int uid)
{
  return sys_kill(uid);
}

// Donne l'ordre au processus de patienter sec secondes
int sleep(int sec)
{
  return sys_sleep(sec);
}

// Donne l'ordre au processus de patienter usec micro-secondes
int usleep(int usec)
{
  return sys_usleep(usec);
}

// Renvoie la dernière erreur générée par le process
int geterreur(char * erreur)
{
  return sys_geterreur(erreur);
}

// Renvoie le numéro du processus
int getpid()
{
  return sys_getpid();
}

// renvoie l'identifiant de l'utilisateur possedant le processus
int getuid()
{
  return sys_getuid();
}

// Change l'identifiant de l'utilisateur.
int setuid(int uid)
{
  return sys_setuid(uid);
}

// Permet d'ajouter incr à la priorité du process
int addpriority(int incr)
{
  return sys_addpriority(incr);
}

int getprocesses(struct procinfo * pi)
{
  return sys_getprocesses(pi);
}

int wait_child()
{
  return sys_wait_child();
}

// attendre qu'un fils meure et rende sa valeur
int wait()
{
    return sys_wait(1);
}
