////////////////
// Pagination
////////////////


#ifdef NEWMM
#include <mem.h>
#endif


void Mappage()
{
  int * p;
  int i;

  for(p = (int *)0x1000; p < (int *)0x3000; p++)
    {
      *p = 0x0;
    }

  p = (int *)0x1000;

  *p = 0x2007;
 
  p = (int *)0x2000;

  for(i = 0; i< 1024/4; i++)
    {
      *p = i*0x1000 + 7;
      p++;
    }
  
}

// La table des zones est située entre 0x04000 et 0x10000
void TableZones()
{
  // Mise à 0
  int * p;
  unsigned char * s;
  int i;

  for(p = (int *)0x4000; p < (int *)0x10000; p++)
    {
      *p = 0x0;
    }

  // On charge les zones système
  s = (unsigned char *)0x4000;

  for(i = 0x0; i < 0x100; i++)
    {
      // On indique le premier méga comme étant alloué, et système, histoire qu'on y touche jamais
      s[i] = 0xc0;
    }
}

// Bon, c'est technique, faut se reporter au schéma, sinon on comprend rien
// Ma page des pages est accédée en 0x10000000
void PageTables()
{
  // Bon, si on se met en virtuel 0x10000000, il faut se mettre en 0x10000000 >> 22 dans la table des swap
  int * p;
  p = (int *)0x1000 + (0x10000000 >> 22);
  *p = 0x3007;

  // Ajout de la première page
  p = (int *)0x3000;
  *p = 0x2007;
}

void Pagination()
{
  #ifdef NEWMM

  /* Initialize la partie statique de la RAM */
  rbmap_static_init ();

  #else
  
  // Création de la table des zones
  TableZones();
  
  #endif	/* NEWMM */
  
   // Mappage à l'identique des 4 premiers MO
  Mappage();

 // Création de la page contenant les pages (1 seul niveau d'indirection)
  PageTables();
}





