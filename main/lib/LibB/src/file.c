// En définissant STRICT, on peut outrepasser l'émulation des fichiers 0, 1, 2 comme fichiers d'entrée standard, de sortie standard, et d'erreur standard. Ainsi, file.o ne dépend plus de console.o


// Gestion de fichier
#include "../include/file.h"

#ifndef STRICT
#include "../include/console.h"
#endif


// Permet de monter ou démonter la disquette
int mount(const char * fs, const char * device, const char * destination, const char * options)
{
#ifdef FAKE
  fakemount(0);
#else
  return sys_mount(fs, device, destination, options);
#endif
}

// Ouvre un fichier
int open(char * file, int type)
{
#ifdef FAKE
  fakeopenf(file);
  return 0;
#else
  return sys_open(file, type);
#endif
}

// Lit au plus nb octets à partir de la position courante
int read(int fd, char * data, int nb)
{
#ifdef FAKE
  fakereadf(fd, data, nb);
#else
  return sys_read(fd, data, nb);
#endif
}

// Ecrit nb octets à partir de la position courante
int write(int fd, char * data, int nb)
{
#ifdef FAKE
  //fakewritef(fd, data, nb);
#else
    return sys_write(fd, data, nb);
#endif
}

// Déplace le fichier
int seek(int fd, int depl, int mode)
{
#ifdef FAKE
  return 0;
#else
  return sys_seek(fd, depl, mode);
#endif
}

// Ferme le fichier
int close(int fd)
{
#ifdef FAKE
  fakeclosef(fd);
#else
  return sys_close(fd);
#endif
}

// Créé un pipe
int pipe(int uid)
{
#ifdef FAKE
  return 0;
#else
  return sys_pipe(uid);
#endif
}

// ioctl - control device
int ioctl(int fd, int call, void * param)
{
    return sys_ioctl(fd,call,param);
}

int unlink(const char *pathname)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
    return 0;
}

int creat(const char *pathname, int mode)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
    return 0;
}

int lseek(int fildes, int offset, int whence)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
    return 0;
}
