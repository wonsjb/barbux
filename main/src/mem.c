//////////////////
// Gestion de la mémoire
/////////////////

#include <mem.h>
#include <process.h>
#include <console.h>


struct mem_info minfo;


/************************************************************/
/* Définitions                                              */
/************************************************************/


#define MEM_ZONE 0x4000
#define MEM_ZONE_SIZE 0x1000	// Pour 8 megs de Ram
#define PERM_MEM 0x3000

// Masques

#define ALLOC_MASQUE	0x80

/************************************************************/
/* Prototypes des fonctions privées                         */
/************************************************************/

void * ChercheEmplacementVide();
void SetMemInfos(void ** pagerep, void ** ttpage, void ** acces, unsigned long cr3);
void SetMemInfosS(void ** pagerep, void ** ttpage, void ** acces, unsigned long cr3, unsigned int meminfo);
int VideEmplacement(int addr);
/************************************************************/
/* Implémentation des fonctions publiques                   */
/************************************************************/


/* Allocation d'une page
Paramètres
	entry -> Zone d'implantation virtuelle de la page
	pagerep -> Adresse virtuelle du répertoire des pages
  
Codes de retour
	0  Tout va bien
	-1 Plus de place en mémoire réelle
	-2 Zone déjà occupée

	** Gestion du multiprocessing **
Les paramètres changent! Maintenant, on ne doit plus transférer pagerep et ttpage, mais
le numéro du process. Si le process est 0, il s'agit du kernel, sinon c'est un 
processus utilisateur, qui possède donc son propre triplet de pages:
pagerep, pg0, ttpage.

Voili!!
*/
// OLD: unsigned int kpage_alloc(void * entry, void * pagerep, void * ttpage)
unsigned int kpage_alloc(void * entry, unsigned long cr3)
{
  void * mem;
  // On va chercher un emplacement vide dans la table des zones, et s'y installer

  mem = ChercheEmplacementVide();
  if(mem == 0) return 1; // Plus de mémoire
  
  return kpage_partage(entry, cr3, mem);
}

/* Libère la page située à l'adresse virtuelle entry
Valeurs de retour:
-1: page non alouée
-2: adresse non valide
-3: bloc système
-4: adresse de table non valide
-5: bloc de page système
*/
int kpage_free(void * entry, unsigned long cr3)
{
  // On choppe l'adresse réelle du truc
  unsigned int * p;
  unsigned int * q;
  unsigned int real;
  int result;
  int i;
  void * pagerep;
  void * ttpage;
  void * acces;

  SetMemInfos(&pagerep, &ttpage, &acces, cr3);

  p = (unsigned int *)pagerep + (((unsigned int)entry & 0xffc00000)>>22);

  if(*p == 0)
    {
      // La page est déjà libérée.
      return -1;
    }

  // Sinon, on cherche un cran au dessous
  // On va à l'adresse virtuelle de la table des pages, situé en acces + rent
  p = (unsigned int*)acces + (((unsigned int)entry & 0xffc00000)>>12);
  
  // On décale de l'adresse correspondante
  p += (((int)entry & 0x003ff000)>>12);

  if(*p == 0)
    {
      // La page est déjà libérée.
      return -1;
    }

  // Sinon, on choppe l'adresse réelle, et on libère
  real = *p;

  result = VideEmplacement(real);

  if(result < 0)
    {
      return result;
    }

  *p = 0;

  // maintenant, il faut libérer la table des pages, si elle est vide
  // On va à l'adresse virtuelle de la table des pages, situé en acces + rent
  p = (unsigned int*)pagerep + (((unsigned int)entry & 0xffc00000)>>22);
  q = (unsigned int*)acces + (((unsigned int)entry & 0xffc00000)>>12);

  for(i = 0; i < 1024; i++)
    {
      if(q[i] != 0) break;
    }
  
  if(i >= 1024)
    {
      // On a tout fait, et tout est vide... Libérons la table des pages!!
      result = VideEmplacement(*p);

      if(result < 0)
	{
	  return (result - 2);
	}

      // Sinon, on vire effectivement la page
      printk("Table supprimée\n");
      *p = 0;
      }
  

  return 0;
}

int kpartage_free(void * entry, unsigned long cr3)
{
  // On choppe l'adresse réelle du truc
  unsigned int * p;
  unsigned int * q;
  unsigned int real;
  int result;
  int i;
  void * pagerep;
  void * ttpage;
  void * acces;


  SetMemInfos(&pagerep, &ttpage, &acces, cr3);

  p = (unsigned int *)pagerep + (((unsigned int)entry & 0xffc00000)>>22);

  if(*p == 0)
    {
      // La page est déjà libérée.
      return -1;
    }


  // Sinon, on cherche un cran au dessous
  p = (unsigned int *)acces + (((unsigned int)entry & 0xffc00000)>>12) + (((unsigned int)entry & 0x003ff000)>>12);

  if(*p == 0)
    {
      // La page est déjà libérée.
      return -1;
    }

  // Sinon, on choppe l'adresse réelle, et on libère surtout pas!!!!
  real = *p;

  if(result < 0)
    {
      return result;
    }

  *p = 0;

  // maintenant, il faut libérer la table des pages, si elle est vide
  p = (unsigned int *)pagerep + (((unsigned int)entry & 0xffc00000)>>22);

  // On récupère l'adresse de début de page
  q = (unsigned int *)acces + (((unsigned int)entry & 0xffc00000)>>12);

  for(i = 0; i < 1024; i++)
    {
      if(q[i] != 0) break;
    }
  
 if(i >= 1024)
    {
      // On a tout fait, et tout est vide... Libérons la table des pages!!
      result = VideEmplacement((int)p);

      if(result < 0)
	{
	  return (result - 2);
	}

      // Sinon, on vire effectivement la page
      *p = 0;
      }
  

  return 0;

}

// Old unsigned int kpage_partage(void * entry, void * pagerep, void * ttpage, void * mem)
unsigned int kpage_partage(void * entry, unsigned long cr3, void * mem)
{
  int * rent;
  //int * addrtb;	// Addresse de la table des pages courante
  int * p;		// Pointeur sur l'entrée dans la table des pages

  void * pagerep; // Répertoire des pages
  void * ttpage; // Page des tables
  void * acces; // Adresse virtuelle d'accès aux tables
  
  int Flags;

  // Remplissage des infos en fontion du numéro de process
  SetMemInfos(&pagerep, &ttpage, &acces, cr3);
  
  if(cr3 == 0 || cr3 == 0x1000)
    {
      Flags = 5;
    }
  else
    {
      if((int)entry < 0x100000) Flags = 5;
      else Flags = 7;
    }

  // On va chercher un emplacement vide dans la table des zones, et s'y installer

  // On vérifie que la table des pages correspondante existe
  rent = (unsigned int*)pagerep + (((unsigned int)entry & 0xffc00000)>>22);
  
  if(*rent == 0)
    {
      // La table des pages n'est pas allouée, il faut donc le faire
      void * table;
      unsigned int * indir;
      int * i;
      int * debut;
      table = ChercheEmplacementVide();
      if(table == 0) 
	{
	  VideEmplacement((int)mem);
	  return 1;
	}
     
      // Sauvegarde de l'addresse réelle dans le répertoire des pages
      *rent = ((unsigned int)table & 0xfffff000)+Flags;
      
      // Sauvegarde de l'adresse virtuelle
      indir = (unsigned int *)pagerep + (((unsigned int)entry & 0xffc00000)>>22);
      *indir = *rent;

      // Sauvegarde de la page par un niveau d'indirection en dessous
      indir = (unsigned int *)ttpage + (((unsigned int)entry & 0xffc00000)>>22);
      
      *indir = *rent;

      // Mise à 0 de la page
      

      debut = (unsigned int*)acces + (((unsigned int)entry & 0xffc00000)>>12);

      for(i = debut; i<debut + 1024; i++)
	{
	  *i = 0x0;
	}
    }  
  // On va à l'adresse virtuelle de la table des pages, situé en acces + rent
  p = (unsigned int*)acces + (((unsigned int)entry & 0xffc00000)>>12);
  
  // On décale de l'adresse correspondante
  p += (((int)entry & 0x003ff000)>>12);

  if(*p == 0)
    {
      // Rien! On s'installe
      *p = ((int)mem & 0xFFFFF000)+Flags;
    }
  else
    {
      VideEmplacement((int)mem);
      return 2;
    }
  

  return (unsigned int)mem;

}

int FreeMemory(unsigned long cr3, unsigned int meminfo)
{
  // C'est parti pour une fonction top délire top dangereuse!!
  // L'algo est simple: on fouille cr3 jusqu'à ce qu'on ait tout
  // nettoyé, puis on met cr3 à 0. Bourrin? Oui.
  int cur;

  void * pagerep; // Répertoire des pages
  void * ttpage; // Page des tables
  void * acces; // Adresse virtuelle d'accès aux tables

  // Remplissage des infos en fontion du numéro de process
  SetMemInfosS(&pagerep, &ttpage, &acces, cr3, meminfo);
  
  for(cur = 0; cur < 1024; cur++)
    {
      unsigned int * addr;
      if((addr = (unsigned int *)((unsigned int *)pagerep)[cur]) != 0)
	{
	  int curtt;
	  int deb;
	  if(cur == 0) deb = 256;
	  else deb = 0;
	  for(curtt = deb; curtt < 1024; curtt++)
	    {
	      unsigned int * pg;
	      if((pg = (unsigned int *)((unsigned int *)acces)[cur*1024 + curtt]) != 0)
		{
		  VideEmplacement((int)pg);
		}
	    }
	  VideEmplacement((int)addr);
	}
    }

  // Pas de libération de cr3
  return 0;
}

int GetUsedMemory()
{
  unsigned char * free;
  int PagesAllouees = 0;

  for(free = (unsigned char *) MEM_ZONE; 
      free < (unsigned char * )(MEM_ZONE + MEM_ZONE_SIZE); 
      free++)
    {
      if((*free) & ALLOC_MASQUE)
	{
	  // On a trouvé une zone pleine! On incrémente
	  PagesAllouees++;
	}
    }
  return PagesAllouees;
}

/************************************************************/
/* Fonctions privées                                        */
/************************************************************/

void * ChercheEmplacementVide()
{
  unsigned char * free;

  for(free = (unsigned char *) MEM_ZONE; 
      free < (unsigned char * )(MEM_ZONE + MEM_ZONE_SIZE); 
      free++)
    {
      if(!((*free) & ALLOC_MASQUE))
	{
	  // On a trouvé une zone vide! On la sauve, et on renvoie son adresse
	  *free = 0x80;
	  return (void *)(((unsigned int)free - MEM_ZONE) * 0x1000);
	}
    }
  return 0;
}

int VideEmplacement(int addr)
{
  unsigned char * bloc;
  bloc = (unsigned char *)MEM_ZONE + (addr / 0x1000);

  if((bloc < (unsigned char *)MEM_ZONE)&&(bloc > (unsigned char *)(MEM_ZONE + MEM_ZONE_SIZE)))
    {
      // Erreur! On est en dehors de la zone, on vire
      return -2;
    } 

  if(*bloc & 0x40)
    {
      // Bloc système, pas touche!!
      return -3;
    }

  // Tout va bien, on relache le bloc
  *bloc = 0x0;

  return 0;
}

void SetMemInfos(void ** pagerep, void ** ttpage, void ** acces, unsigned long cr3)
{
  if(cr3 == 0 || cr3 == 0x1000)
    {
      // Processus système
      *pagerep = (void *)0x1000;
      *ttpage = (void *)0x3000;
      *acces = (void *)0x10000000;
    }
  else
    {
      unsigned int prep = cr3;
      unsigned int tt = cr3 + 0x1000;
      unsigned int acc = 0x70000000;
      unsigned int * p;
      p = (unsigned int *)0x1000 + (0x70000000 >> 22);
      *p = 5+(int) current->meminfo;     //0x103000 + 7;
      *pagerep = (void *)prep;
      *ttpage = (void *)tt;
      *acces = (void *)acc;
    }
}

void SetMemInfosS(void ** pagerep, void ** ttpage, void ** acces, unsigned long cr3, unsigned int meminfo)
{
  if(cr3 == 0 || cr3 == 0x1000)
    {
      // Processus système
      *pagerep = (void *)0x1000;
      *ttpage = (void *)0x3000;
      *acces = (void *)0x10000000;
    }
  else
    {
      unsigned int prep = cr3;
      unsigned int tt = cr3 + 0x1000;
      unsigned int acc = 0x70000000;
      unsigned int * p;
      p = (unsigned int *)0x1000 + (0x70000000 >> 22);
      *p = 5+(int) meminfo;     //0x103000 + 7;
      *pagerep = (void *)prep;
      *ttpage = (void *)tt;
      *acces = (void *)acc;
    }
}


// fonction de comptage de la mémoire
// pour le moment cela ne marche pas
static unsigned int taille_mem;
void testmemoire()
{
    unsigned int * a;

    a=(int*)0x100000;

    while(1)
    {
	*a = 0x55555555;
	if(*a!=0x55555555) break;
	*a = 0xAAAAAAAA;
	if(*a!=0xAAAAAAAA) break;
	a++;
    }
    taille_mem = (unsigned int) a;
}
    
unsigned int get_taille_memoire()
{
    return taille_mem;
}


void e820_map_init (void)
{
	struct realdata *data = (struct realdata *) REALMODE_DATA;
	int i;

	minfo.map.n_entries = data->n_e820_entries;

	/* FIXME: Use memcpy() instead of bourrinage */
	for (i = 0; i < MAX_E820_ENTRIES; i++) {
		minfo.map.entries[i].start = data->e820[i].start;
		minfo.map.entries[i].size = data->e820[i].size;
		minfo.map.entries[i].type = data->e820[i].type;
	}

	if (data->e801_low_sz && data->e801_high_sz) {
		minfo.lowmem = data->e801_low_sz;
		minfo.highmem = data->e801_high_sz;
		minfo.src = 0xe801;
	}

	else {
		minfo.lowmem = data->old_low_sz;
		minfo.highmem = data->old_high_sz;
		minfo.src = 0x88;
	}
	
	minfo.phys_pages = ((minfo.lowmem + minfo.highmem) * 1024) / PAGE_SIZE;
	minfo.used_pages = 0;
	minfo.heap_pages = 0;
}

const char *e820_str (uint32_t type)
{
	switch (type) {
		case E820_RAM:
			return "Usable";
		case E820_RESERVED:
			return "Reserved";
		case E820_ACPI:
			return "ACPI Data";
		case E820_NVS:
			return "ACPI NVS";
		default:
			return "Unknown";
	}
}

void print_mem_infos (void)
{
	#ifdef NEWMM
	printk ("\nmm: Using NEWMM code by RMP.\n");
	printk ("This is a testing memory manager!\n");
	printk ("Do not send us bug reports until it's finished\n\n");
	#endif

	if (minfo.map.n_entries > 0) {
		int i;

		printk ("e820 map (%d entries):\n", minfo.map.n_entries);
		for (i = 0; i < minfo.map.n_entries; i++)
			printk ("0x%.8X - 0x%.8x, type: %s\n",
				(uint32_t) minfo.map.entries[i].start,
				(uint32_t) (minfo.map.entries[i].start + minfo.map.entries[i].size),
				e820_str (minfo.map.entries[i].type)
			);
	}
	else
		printk ("No e820 map, comply to your BIOS constructor\n");

	printk ("Memory infos (from %xh): low %d kB, high %d kB, total %d kB\n",
		(uint32_t) minfo.src,
		(int) minfo.lowmem, (int) minfo.highmem,
		(int) (minfo.lowmem + minfo.highmem));

	printk ("Physical pages: %d used, %d free, %d total\n", minfo.used_pages,
		minfo.phys_pages - minfo.used_pages,
		minfo.phys_pages);
}

