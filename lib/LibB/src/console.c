// Gestion de console
#include "../include/console.h"
#include "../include/ioctl.h"

FILE __stdin = {NULL,0,0,0,0};
FILE __stdout = {NULL,0,0,0,1};
FILE __stderr = {NULL,0,0,0,2};


FILE * stdin = &__stdin;
FILE * stdout = &__stdout;
FILE * stderr = &__stderr;


// Envoie un caractère à la position courante dans la console courante
void putchar(char c)
{
#ifdef FAKE
  write(1, &c, 1);
#else
//  sys_putchar(c);
  write(1, &c, 1);
#endif
}

// Envoie le prochain caractère situé dans le buffer clavier de la console courante

char getc()
{
    return getchar(1);
}

char getchar(int block)
{
#ifdef FAKE
  char c;
  read(0, &c, 1);
  return c;
#else
//  sys_getchar(block);
  char c;
  if(block) ioctl(0,BLOCK,NULL);
  else ioctl(0,NOBLOCK,NULL);
  read(0, &c, 1);
  return c;
#endif
}

// Créé une nouvelle console. Renvoie l'identifiant de la console
// $$ paramètre numéro d'écran???
int console_create()
{
#ifdef FAKE
  return 0;
#else
  sys_console_create();
#endif
}

int setxy(int x, int y)
{
  return sys_setxy(x, y);
}

int getconsole()
{
  return sys_getconsole();
}

int writestring(char * data, int nb)
{
/*  int i;
  for(i=0; i < nb; i++) sys_putchar(data[i]);
  return i;*/
  return write(1,data,nb);
}

void clear()
{
  int i;
  int j;
  puts("\033\007");
  for(i = 0; i < 25; i++)
    {
      setxy(0,i);
      for(j = 0; j  < 80; j++)
	{
	  putchar(' ');
	}
    }
  setxy(10,10);
}

int isatty ( int desc )
{
    if(desc<=2 && desc>=0) return 1;
    return 0;
}

int keymap(char * min, char * maj, char * altg) {
    return sys_keymap(min,maj,altg);
}
