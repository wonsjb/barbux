/* $Id: fat12.c,v 1.3 2006/01/14 15:16:42 barbux Exp $ */

#include <fat12.h>
#include <stdio.h>
#include <floppy.h>
#include <process.h>
#include <io.h>
#include <string.h>
#include <kalloc.h>
#include <barbux.h>

/***************************************/
/* Définitions                         */
/***************************************/
#define NB_FILES 20 // Nombre max de fichiers ouverts simultanément

/*****************************************/
/* Variables d'état                      */
/*****************************************/

// Type fichier:
// 0 -> rootdir
// 1 -> fichier normal
// 2 -> directory
unsigned char secteur [512];

// FAT
char * Fat = 0x0;
int IsFatLoaded;
int SecIndex;

/****************************************/
/* Interface des fonctions externes     */
/****************************************/
void init_floppy();
void read_floppy(char *,int i,int nb);
void write_floppy(char *,int i,int nb);


/****************************************/
/* Interface des fonctions secondaires  */
/****************************************/
int IsFat12();
void LoadFat(int num);
int GetNextEntry(Vortex * f, unsigned char * entry);
int  ProcessEntry(unsigned char * entry, fichier12 * f12);
void LoadSecteur(Vortex * f, int num);
void CopieNom(char * unin, char * nom);
void getheure(heure * h, unsigned short hh);
void getdate(date * d, unsigned short dd);
int recherchef12(char * s, Vortex * vort, fichier12 * f12);
unsigned short GetNextSecteur(unsigned short secteur);
unsigned short GetFreeSecteur();
int CreateFichier(Vortex * dir, char * nom);
int Rewind(Vortex * v);

// Recherche dans la liste des fichiers
int ChercheNumLibre();

/*****************************************/
/* Interface des fonctions utilitaires   */
/*****************************************/
void memcopy(void * dest, void * src, int size);
void memset(void *dest, char s, int size);
int strncomp(char * str1, char * str2, int n);
int getnextchar(char c, char * s);
int getprecchar(char c, char * s);
int stringlen(char * s);

/******************************************/
/* Implémentation de la fat12             */
/******************************************/

int fat12_mount(struct vfs_rep * racine)
{
  // On monte le truc, après avoir vérifié qu'aucune FAT n'était montée
      if(Fat == 0x0)
	{
	  init_floppy();
	  Fat = (char *)kalloc(512*9*sizeof(char));
	  LoadFat(1);
	  IsFatLoaded = 1;
	  SecIndex = 33;
	 
	  if(racine!=NULL)
	  {
	    racine->open=open_fat_12;
	    racine->exec=exec_fat_12;
	    racine->umount=fat12_umount;

	    racine->kill = NULL;

	    racine->owner = current->uid;
	  }
	  
	  return 0;
	}
      else
	{
	  // La fat est déjà montée
	  return 1;
	}
}

int fat12_umount(struct vfs_rep * racine)
{
    {
      // On démonte le truc après avoir vérifié qu'une FAT était bien montée
      if(Fat != 0x0)
	{
	  kfree(Fat);
	  Fat = NULL;
	  IsFatLoaded = -1;
	  Fat = 0x0;
	  return 0;
	}
      else
	{
	  return 1;
	}
    }
}


// Bon, on se décide une bonne fois pour toutes: 1 = read, 2 = write. Voilà!
int openf(char * nom,Vortex ** vort, int type)
{
  // Est-ce que la disquette est montée???
  if(IsFatLoaded != 1)
    {
      return -1;
    }

  // On créé un vortex	
  *vort = (Vortex *)kalloc(sizeof(Vortex)); 
  (*vort)->typefichier = -1;
  (*vort)->ID = -1;
  // On vérifie que la disquette est bien fat12 (et par extension, qu'elle est toujours présente)
  if(!IsFat12())
    {
      kfree(*vort);
      *vort = NULL;
      return -2;
    }

  while(*nom == '/') nom++;

  if(*nom == '\0')
    {
      // Dans ce cas, le fichier est "/", c'est donc la rootdir.
      (*vort)->typefichier = 0;
      (*vort)->CurSecteur = -1;
      (*vort)->Current = -1;
    }
  else
    {
      // On choppe le / précédent
      int c = getprecchar('/', nom);
      int cf = c;
      char recnom[255];
      int numfile;
      Vortex * fprec;
      // On copie le nom du dessous
      memcopy(recnom, nom, c*sizeof(char));
      // Ajustements sur le nom
      if(c > 0)
	{
	  c--;
	  while((recnom[c] == '/')&&(c > 0)) c--;
	  recnom[c+1] = '\0';
	}
      if(c <= 0)
	{
	  // On est à la fin
	  recnom[0] = '\0';
	}
      // On ouvre le fichier précédent
      numfile = openf(recnom,&fprec, 1);
      if(numfile < 0) return numfile;
      // Si on est en mode création, c'est limite normal qu'on trouve rien.
      // Attention, on a pas géré le cas où on veut créer un fichier qui existe
      if(recherchef12(&nom[cf+1], fprec, &((*vort)->f12)) == -1)
	{
	  if(type == 2)
	    {
	      // On créé une nouvelle entrée, et on bouge de là!!
	      // On doit créer un fichier dans le répertoire fprec
	      // Extraction du nom du fichier:
	      char curnom[255];
	      Rewind(fprec);
	      memcopy(curnom, &nom[cf+1], strlen(&nom[cf+1]));
	      curnom[strlen(&nom[cf+1])] = '\0';
	      CreateFichier(fprec, curnom);
	      closef(&fprec);
	      return 1;
	    }
	  else
	    {
	      // Ouuhhhh, on a pas trouvé, le fichier, il n'existe pas... Bah on renvoie l'erreur -3
	      closef(&fprec);
	      return -3;
	    }
	}
      closef(&fprec);
      // On regarde les attributs du nouveau fichier, et on l'ouvre
      
      if((*vort)->f12.attributs & 0x10) // C'est un sous-répertoire
	{
	  (*vort)->typefichier = 2;
	  (*vort)->CurSecteur = 31 + (*vort)->f12.cluster;
	  // Chargement du secteur correspondant au cluster
	  LoadSecteur((*vort), (*vort)->CurSecteur);
	  (*vort)->Dirty = 0;
	  (*vort)->Current = 0;
	  return(1);
	}
      else
	{
	  strncpy((*vort)->prec, recnom, 255);
	  (*vort)->typefichier = 1;
	  // Chargement du secteur correspondant au cluster, s'il existe
	  if((*vort)->f12.taille != 0)
	    {
	      (*vort)->CurSecteur = 31 + (*vort)->f12.cluster;
	      LoadSecteur((*vort), (*vort)->CurSecteur);
	    }
	  (*vort)->Dirty = 0;
	  (*vort)->Current = 0;
	  return(1);
	}
    }
  
  return (1);
}

int readf(Vortex * nf, char * data, int nb)
{
  // On vérifie que le numéro est valide
  if(nf == NULL) return 0;
  // On regarde les attributs du fichier
  if((nf->typefichier == 0)||(nf->typefichier == 2))
    {
      // Si nb = taille de vfs_fichier, on sort un vfs_fichier!!
      if(nb == sizeof(vfs_fichier))
	{
	  int out;
	  unsigned char entry[32];
	  fichier12 f12;
	  f12.lfn = 0;
	  vfs_fichier * vfsf = (vfs_fichier *)data;
	  do
	    {
	      if(GetNextEntry(nf, entry) == -1)
		return 0;
	    }
	  while((out = ProcessEntry(entry, &f12)) == 0);

	  if(out <= 0) return 0;

	  memcpy(vfsf->nom, f12.nom, 255*sizeof(char));
	  memcpy(&vfsf->heuremodif, &f12.heuremodif, sizeof(heure));
	  memcpy(&vfsf->datemodif, &f12.datemodif, sizeof(date));
	  memcpy(&vfsf->dernieraccess, &f12.dernieraccess, sizeof(date));
	  memcpy(&vfsf->heurecreation, &f12.heurecreation, sizeof(heure));
	  memcpy(&vfsf->datecreation, &f12.datecreation, sizeof(date));
	  vfsf->taille =  f12.taille;
	  return sizeof(vfs_fichier);
	}
      else
	{
	  // C'est une directory. On choppe la prochaine entrée
	  unsigned char entry[32];
	  int i;
	  ((fichier12*)data)->lfn = 0;
	  for(i = 0; i < nb/sizeof(fichier12); i++)
	    {
	      do
		{
		  if(GetNextEntry(nf, entry) == -1)
		    return 0;
		}
	      while(ProcessEntry(entry, (fichier12 *)(data+i*sizeof(fichier12))) == 0);
	      if(((fichier12 *)(data+i*sizeof(fichier12)))->lfn == -1) return i*sizeof(fichier12);
	    }
	  return nb;
	}
    }
  else
    {
      char * c = data; // Pointeur sur le buffer d'écriture
      int nbr = 0; // Nombre réel d'octets lus
      int nfc = nf->Current;
      int nfs = nf->CurSecteur;

      if(nf->Dirty != 0)
	{
	  LoadSecteur(nf, nfs);
	}

      // On gère le dépassement de taille...
      if(nb > nf->f12.taille - nf->Current)
	{
	  nb = nf->f12.taille - nf->Current;
	}

      while(nbr < nb)
	{
	  // Combien faut-il lire?
	  int NbALire = 512 - (nfc%512);

	  if(NbALire > nb - nbr)
	    {
	      NbALire = nb - nbr;
	    }
	  memcopy(c, nf->secteur+(nfc%512), NbALire * sizeof(char));
	  // On passe au prochain secteur
	  nfc += NbALire;
	  if(nfc%512 == 0)
	  {
		nfs = GetNextSecteur(nfs-31)+31;
		if(nfs >= 0xff8) 
		  {
		    return nbr;
		  }
		LoadSecteur(nf, nfs);
	  }
	  nbr += NbALire;
	  c += NbALire;
	}
      
      nf->Current = nfc;

      return nbr;
    }
}

int writef(Vortex * nf, char * data, int nb)
{
  printk("On ecrit\n");
  return 0;
}

int seekf(Vortex * nf, int dec, int from)
{
  // On vérifie que le numéro est valide
  if(nf == NULL) return 0;
  // On regarde les attributs du fichier
  if((nf->typefichier == 0)||(nf->typefichier == 2))
    {
      // C'est une directory. On fait quoi?

      return 0;
    }
  else
    {
      int nbr;
      int nfc;
      int nfs;

      if(from == 1)
	{
	  nf->Current = 0;
	  nf->CurSecteur = 31 + nf->f12.cluster;
	}

      nbr = 0; // Nombre réel d'octets décalés
      nfc = nf->Current;
      nfs = nf->CurSecteur;

      // On gère le dépassement de taille...
      if(dec > nf->f12.taille - nf->Current)
	{
	  dec  = nf->f12.taille - nf->Current;
	}

      while(nbr < dec)
	{
	  // De combien faut-il décaler?
	  int NbALire = 512 - (nfc%512);

	  if(NbALire > dec - nbr)
	    {
	      NbALire = dec - nbr;
	    }
	  // On passe au prochain secteur
	  nfc += NbALire;
	  if(nfc%512 == 0)
	  {
		nfs = GetNextSecteur(nfs-31)+31;
		nf->Dirty = 1;
		if(nfs >= 0xff8) 
		  {
		    return nbr;
		  }
	  }
	  nbr += NbALire;
	}
      
      nf->Current = nfc;
      nf->CurSecteur = nfs;

      return nbr;
    }  
}

void closef(Vortex ** nf)
{
  // On vérifie que le numéro est valide
  if(*nf == NULL) return;
  // TODO: si une modification a eut lieu, copier le secteur sur la disquette
  // On libère tout
  kfree(*nf);
  *nf = NULL;
}

/*****************************************/
/* Implémentation des fcts secondaires   */
/*****************************************/
void LoadSecteur(Vortex * f, int num)
{
  read_floppy((char*) f->secteur,num,1);
  f->CurSecteur = num;
}

void SaveSecteur(Vortex * f, int num)
{
  write_floppy((char*) f->secteur, num, 1);
  f->Dirty = 0;
}

void LoadFat(int num)
{
  int depart;
  int i;
  if(num == 1) depart = 1;
  else depart = 10;

  // On copie tous les secteurs de la Fat 1 à 10.
  // Attention! Vu que c'est du DMA, il faut passer par notre secteur
  // temporaire en variable globale (sous la barre des 1 mega)
  for(i = depart; i < depart + 9; i++)
    {
      read_floppy((char*) secteur,i,1);
      memcopy((Fat+(i-depart)*512), secteur, 512*sizeof(char));
    }
}
int IsFat12()
{
  char type[8];
  // Puis on lit le premier secteur
  read_floppy((char*) secteur,0,1);
  // Et on regarde si c'est bien de la fat12
  memcopy(type, &secteur[0x36], 8*sizeof(char));
  if(strncomp(type, "FAT12   ", 8))
    {
      return 0 ;
    }
  return 1; 
}

// Choppe la prochaine entrée de répertoire
// 0 => C'est bonnard
// -1 => Fin du répertoire
int GetNextEntry(Vortex * f, unsigned char * entry)
{
  // Est-ce la rootdir?
  if(f->typefichier == 0)
    {
      // si rien n'est chargé, on charge le rootsecteur
      if(f->CurSecteur < 0)
	{
	  LoadSecteur(f, 19);
	  f->Current = 0;
	}
      // Si Current est au max, on passe au suivant
      if(f->Current >= 512)
	{
	  if(f->CurSecteur >= 32)
	    {
	      return -1;
	    }
	  else
	    {      
	      f->CurSecteur++;
	      LoadSecteur(f, f->CurSecteur);
	      f->Current = 0;
	    }
	}
      // On lit l'entrée courante
      memcopy(entry, f->secteur + f->Current, 32*sizeof(char));
      // Puis on incrémente Current
      f->Current += 32;
    }
  else
    {
      // C'est une subdirectory
      // Quelques tests...
      if(f->CurSecteur < 0) return -1; // Gros problème...
      // Si Current est au max, on passe au suivant
      if(f->Current >= 512)
	{
	  int NextCluster;
	//  int CurCluster = f->CurSecteur;
	  NextCluster = GetNextSecteur(f->CurSecteur - 31);
	  if(NextCluster + 31 >= 0xff8)
	    {
	      // Fin du secteur, c'est foutu
	      return -1;
	    }
	  // Sinon, tout va bien, on continue
	  f->CurSecteur = NextCluster + 31;
	  LoadSecteur(f, f->CurSecteur);
	  f->Current = 0;
	}
      // On lit l'entrée courante
      memcopy(entry, f->secteur + f->Current, 32*sizeof(char));
      // Puis on incrémente Current
      f->Current += 32;
    }
  return 0;
}

int ProcessEntry(unsigned char * entry, fichier12 * f12)
{
  if(entry[0] == 0) // C'est fini!!
    {
      f12->lfn = -1;
      return -1;
    }
  else if(entry[0] == 0xe5)
    {
      // Cherchons l'entrée suivante
      return 0;
    }
  else 
    {
      unsigned short t;
      unsigned short cluster;
      // C'est une vraie entrée!! Youpie!
      // Testons s'il s'agit d'une LFN:
      memcopy(&cluster, &entry[0x1a], 2*sizeof(char));
      if((entry[0x0b] == 0x0f)&&(cluster == 0))
	{
	  // C'est une LFN!!
	  int n = 13 * ((entry[0]&0x0f) - 1);
	  if(entry[0]&0x40) // C'est la première lfn... Argh!!
	    {
	      // Nettoyage de tout le bousin
	      int i;
	      int n = 13 * ((entry[0]&0x0f) - 1);
	      for(i=0; i < 255; i++)
		{
		  f12->nom[i] = ' ';
		}
	      // Passage en lfn
	      f12->lfn = 1;
	      f12->nom[n + 13] = '\0';
	      f12->ext[0] = '\0';
	    }
	  // Puis copie du nom
	  CopieNom((char*) &entry[0], &f12->nom[n]);
	  return 0;
	}
      else
	{
	  // Etait-on en fichier long? Si oui, on ne copie pas le nom, ni l'extension
	  if(f12->lfn == 0)
	    {
	      memcopy(f12->nom, &entry[0], 8*sizeof(char));
	      memcopy(f12->ext, &entry[8], 3*sizeof(char));
	      
	      f12->nom[8] = '\0';
	      f12->ext[3] = '\0';
	    }
	  memcopy(&t, &entry[0xe], 2*sizeof(char));
	  getheure(&f12->heuremodif, t);
	  memcopy(&t, &entry[0x10], 2*sizeof(char));
	  getdate(&f12->datemodif, t);
	  memcopy(&t, &entry[0x12], 2*sizeof(char));
	  getdate(&f12->dernieraccess, t);
	  memcopy(&t, &entry[0x16], 2*sizeof(char));
	  getheure(&f12->heurecreation, t);
	  memcopy(&t, &entry[0x18], 2*sizeof(char));
	  getdate(&f12->datecreation, t);
	  memcopy(&f12->taille, &entry[0x1c], 4*sizeof(char));
	  memcopy(&f12->attributs, &entry[0x0b], sizeof(char));
	  memcopy(&f12->cluster, &entry[0x1a], 2*sizeof(char));
	  return 1;
	}
    }
}

void getheure(heure * h, unsigned short hh)
{
  h->heures = (char)((hh & 0xf800)>>11);
  h->minutes = (char)((hh & 0x07e0)>>5);
  h->secondes = (char)((hh & 0x001f)*2);
}

unsigned short heures(heure h)
{
  unsigned short hh;
  hh = (h.heures)<<11;
  hh += (h.minutes)<<5;
  hh += (h.secondes/2);
  return hh;
}

void getdate(date * d, unsigned short dd)
{
  d->annee = 1980 + ((dd & 0xfe00)>>9);
  d->mois = (char)((dd & 0x01e0)>>5);
  d->jour = (char)(dd & 0x001f);
}

unsigned short dateds(date d)
{
  unsigned short dd;
  dd = (d.annee - 1980)<<9;
  dd += (d.mois)<<5;
  dd += d.jour;
  return dd;
}

void CopieNom(char * unin, char * nom)
{
  int i;
  for(i = 0; i < 5; i++)
    {
      nom[i] = unin[i*2 + 1];
    }
  for(i = 7; i < 13; i++)
    {
      nom[i-2] = unin[i*2];
    }
  for(i = 14; i < 16; i++)
    {
      nom[i-3] = unin[i*2];
    }
}

int recherchef12(char * s,Vortex * vort, fichier12 * f12)
{
    while(readf(vort, (char *)f12, sizeof(fichier12)) >= 1)
    {
      char nom[255];
      // Il faut recréer le nom. Si c'est un non LFN, piece of cake. Sinon, faut recoller les bouts
      
      if(f12->lfn == 1)
	{
	  int n = stringlen(f12->nom);
	  memcopy(nom, f12->nom, n+1);
	  while(nom[n-1] == ' ') n--;
	  nom[n] = '\0';
	}
      else
	{
	  int n = stringlen(f12->nom);
	  memcopy(nom, f12->nom, n);
	  while(nom[n-1] == ' ') n--;
	  if(f12->attributs & 0x10)
	    {
	      nom[n] = '\0';
	    }
	  else
	    {
	      if(f12->ext[0] != '\0')
		{
		  nom[n] = '.';
		  memcopy(&nom[n+1], f12->ext, 4);
		  nom[n+4] = '\0';
		}
	      else
		{
		  nom[n] = '\0';
		}
	    }
	}
      // Maintenant, on peut comparer les noms
      if(strncomp(s, nom, 255) == 1) return 1;
    }
  return -1;
}

unsigned short GetNextSecteur(unsigned short secteur)
{
  unsigned short t;
  if(secteur % 2 == 0)
    {
      memcopy(&t, &Fat[(secteur * 3) / 2], 2*sizeof(char));
      t = t & 0x0fff;
    }
  else
    {
      memcopy(&t, &Fat[(secteur * 3) / 2], 2*sizeof(char));
      t = t >> 4;
    }
  return t;
}

// Assigne le dernier secteur, le rattache au précédent, et renvoie son numéro.
unsigned short AddSecteur(unsigned short prec)
{
  unsigned short t;
  unsigned short n = GetFreeSecteur();
  if(n != 0)
    {
      if(prec % 2 == 0)
	{
	  memcopy(&t, &Fat[(prec * 3) / 2], 2*sizeof(char));
	  t = (t & 0xf000) + n;
	  memcopy(&Fat[(prec * 3) / 2], &t, 2*sizeof(char));
	}
      else
	{
	  memcopy(&t, &Fat[(prec * 3) / 2], 2*sizeof(char));
	  t = (t & 0x000f) + (n << 4);
	  memcopy(&Fat[(prec * 3) / 2], &t, 2*sizeof(char));
	}  
      if(n % 2 == 0)
	{
	  memcopy(&t, &Fat[(n * 3) / 2], 2*sizeof(char));
	  t = (t & 0xf000) + (0x0fff);
	  memcopy(&Fat[(n * 3) / 2], &t, 2*sizeof(char));

	}
      else
	{
	  memcopy(&t, &Fat[(n * 3) / 2], 2*sizeof(char));
	  t = (t & 0x000f) + 0xfff0;
	  memcopy(&Fat[(n * 3) / 2], &t, 2*sizeof(char));	  
	}
    }
  return n;
}

// Trouve un secteur libre
unsigned short GetFreeSecteur()
{
  int n;
  int i;
  for(i = SecIndex; i < 2880; i++)
    {
      if(GetNextSecteur(i) == 0x0)
	{
	  // On a trouvé un secteur libre!!
	  n = i;
	  break;
	}
    }
  if(i == 2880)
    {
      for(i = 33; i < SecIndex; i++)
	{
	  if(GetNextSecteur(i) == 0x0)
	    {
	      // On a trouvé un secteur libre!!
	      n = i;
	      break;
	    }
	}      
    }
  if(i == SecIndex)
    {
      // Plus de secteurs libres
      return 0;
    }

  return n;
}

void CreateEntry(char * fichier, char * nom)
{
  memcopy(fichier, nom, 8*sizeof(char));
  memcopy(&fichier[8], "\0  ", 3*sizeof(char));
  memcopy(&fichier[0xb], (void *) 0x20, 1*sizeof(char));
  memset(&fichier[0xc], 0, 20*sizeof(char));
}

// Codes d'erreur:
// -1: disque full
// -2: rootdir full
int CreateFichier(Vortex * dir, char * nom)
{
  unsigned char * prec = dir->secteur+ dir->Current;
  unsigned char entry[32];
  char r = 1;
  while(r == 1)
    {
      if(GetNextEntry(dir, entry))
	{
	  // Si res = -1, c'est qu'on a plus de place dans la dir. Il faut tester alors le type de dir
	  if(dir->typefichier == 0)
	    {
	      // La rootdir est pleine, rien à faire
	      return -2;
	    }
	  else
	    {
	      // Rajouter une entrée dans la directory, et continuer.
	      // On rajoute le nouveau cluster
	    //  int i;
	      dir->Current = 32;
	      dir->CurSecteur = AddSecteur(dir->CurSecteur - 31) + 31;
	      if(dir->CurSecteur == 0)
		{
		  // Disque plein
		  Rewind(dir);
		  return -1;
		}
	      LoadSecteur(dir, dir->CurSecteur);
	      entry[0] = 0x0;
	    }
	}

      // Tout va bien, continuons
      if((entry[0] == 0xe5)||(entry[0] == 0))
	{
	  // C'est bon, on a trouvé un secteur
	  char fichier[32];
	  CreateEntry(fichier, nom);
	  memcopy(dir->secteur + dir->Current - 32*sizeof(char), fichier, 32*sizeof(char));
	  // On sauve le secteur une première fois...
	  SaveSecteur(dir, dir->CurSecteur);
	  // Puis, on met bien le suivant à 0.
	  prec = dir->secteur+ dir->Current;
	  if(GetNextEntry(dir, entry) == -1)
	    {
	      r = 0;
	      dir->Current = 32;
	      dir->CurSecteur = AddSecteur(dir->CurSecteur - 31) + 31;
	      if(dir->CurSecteur == 0)
		{
		  // Disque plein
		  Rewind(dir);
		  return -1;
		}
	      dir->secteur[0] = 0;
	      SaveSecteur(dir, dir->CurSecteur);
	    }
	  else
	    {
	      *(prec) = 0;
	      r = 0;
	    }
	  // Et une deuxième
	  SaveSecteur(dir, dir->CurSecteur);
	}
      else
	{
	  prec = dir->secteur + dir->Current;
	}
    }
  return 0;
}

void addfat12entry(char * nom)
{
//  char entry[32];
}

// On rembobine le fichier
int Rewind(Vortex * v)
{
  int temp;
  if(v->typefichier == 0) // Si le fichier est la rootdir
    {
      temp = v->CurSecteur;
      v->CurSecteur = 19; // On se met à 19
    }
  else
    {
      temp = v->CurSecteur;
      v->CurSecteur = 31 + v->f12.cluster; // Sinon, position standard
    }
  if(temp != v->CurSecteur) // On recharge le bon secteur s'il a changé
    {
      LoadSecteur(v, v->CurSecteur);
    }
  v->Current = 0;
  return 0;
}

/******************************************/
/* Implémentation des utilitaires         */
/******************************************/

void memcopy(void * dest, void * src, int size)
{
  char * pdest = (char *)dest;
  char * psrc = (char *)src;
  int i;
  for(i = 0; i < size; i++, pdest++, psrc++)
    {
      *pdest = *psrc;
    }
}

void memset(void *dest, char s, int size)
{
  char * pdest = (char *)dest;
  int i;
  for(i = 0; i < size; i++, pdest++)
    {
      *pdest = s;
    }
}

int strncomp(char * str1, char * str2, int n)
{
  int i;
  for(i = 0; i < n; i++, str1++, str2++)
    {
      if(*str1 != *str2) return 0;
      if(*str1 == '\0') return 1;
    }
  return 0;
}

// La fonction getnextchar renvoie le dernier caractère c de la première suite de caractères c rencontrés
// exemple: getnextchar('c', "abcccdefabcdef" renvoie 4, car 4 est le dernier c de la première suite de c
// Si c n'est pas trouvé, la fonction renvoie -1
int getnextchar(char c, char * s)
{
  int i = 0;
  do
    {
      if(s[i] == c)
	{
	  // On entre dans la deuxième phase: aller au fond de la suite de c
	  while(s[i] == c) i++;
	  return i;
	}
      i++;
    }
  while(s[i] != '\0');
  return -1;
}

// Fonctionne grosso modo comme getnextchar, mais à l'envers (eh oui!)
int getprecchar(char c, char * s)
{
  int i = stringlen(s);
  do
    {
      if(s[i] == c) return i;
      i--;
    }
  while(i >= 0);
  return -1;
}

int stringlen(char * s)
{
  int i = 0;
  while(s[i] != '\0') i++;
  return i;
}

//static char bu[256];

int read_fat_12(char * dest, int nb, struct fichier * fich)
{
/*   struct process * gest;
    if(disque_a.used !=0)
    {
	return -4;
    }
        printk("pipapluf, %x\n",fich->owner->context->cr3);
    disque_a.used=1;
    disque_a.ordre=2;
    disque_a.p=current;
    disque_a.buf=dest;
    disque_a.fd=fich->nb;
    disque_a.nb=nb;
//    printk("read_fat_12!!!\n");
        gest = get_process(pid_gestion_disque); //
	wake_up(gest);      			// Reveil du process de d7  
    
    return -2;
*/
    int i=0,j;
    char * b;
    char bu[512];
    //printk("demande de read...\n");

    while(i<nb)
    {
        j=readf(((Vortex*)fich->data),bu,((nb-i)<512)?(nb-i):512);
        if (j==0) break;
        b=(char*) dest;
        b+=i;
	get_cr3(fich->owner->context->cr3);
        memcpy(b,bu,j);
        get_system_cr3();
        i+=j;

       // printk("lecture de %d octet vers %x\n",j,b) ;
    }

    //printk("fin de demande de read...\n");
    
    return i;
 
}

int write_fat_12(char * dest, int nb, struct fichier * fich)
{
/*    struct process * gest;
    if(disque_a.used !=0)
    {
        return -4;
    }
    disque_a.used=1;
    disque_a.ordre=3;
    disque_a.p=current;
    disque_a.buf=dest;
    disque_a.fd=fich->nb;
    disque_a.nb=nb;

        gest = get_process(pid_gestion_disque); //
        wake_up(gest);                          // Reveil du process de d7  

    return -2;*/
    int i=0,j;
    char * b;
    char bu[512];
    //printk("demande de write...\n");

    while(i<nb)
    {
        b=(char*)dest;
        b+=i;


        get_cr3(fich->owner->context->cr3);
        memcpy(bu,b,((nb-i)<512)?(nb-i):512);
        get_system_cr3();

        j=writef(((Vortex*)fich->data),bu,((nb-i)<512)?(nb-i):512);
        if (j==0) break;
        i+=j;

        // printk("ecriture de %d octet a partir de %x\n",j,b) ;
    }

    return i;

}

int close_fat_12(struct fichier * fich)
{
    return 0;
}


int open_fat_12(struct process * p, char * name, int param,struct vfs_rep * vfs)
{
    int i,j;
    char bu[256];
    i=get_first_libre(p->fichier);
    if(i==-1)
    {
	return -6;
    } 
    p->fichier[i]=kalloc(sizeof(struct fichier));
    p->fichier[i]->nb=i;

//    printk("open !!! %s \n",name);
    if(vfs==NULL)
    {
	get_cr3(p->context->cr3);
	strncpy(bu,name,255);
	get_system_cr3();
	j=openf(bu,(Vortex **) &(p->fichier[i]->data), param);
    } else j=openf(name,(Vortex **) &(p->fichier[i]->data), param);

//    printk("openf a dit %d!!!\n",j);

    if(j<0)
    {
	kfree(p->fichier[i]);
	p->fichier[i]=NULL;
	return j;
    }
    p->fichier[i]->read = &read_fat_12;
    p->fichier[i]->close = &close_fat_12;
    p->fichier[i]->write = &write_fat_12;
    p->fichier[i]->ioctl=NULL;
    p->fichier[i]->owner = p;

    //p->state=SYSTEM;
    ((Vortex*)p->fichier[i]->data)->ID=i;

//    printk("fin de open ... %d\n",i);
    return i;
}

int exec_fat_12(struct process * p, char * name,int console,int block, struct vfs_rep * vfs)
{
    char * buf;
    int i;
    Vortex * newp;
    struct process * proc;
    char bu[256];
//    printk("demande de exec... %s,%d,%d\n", name,console,block);

    if(vfs==NULL)
    {
	get_cr3(p->context->cr3);
	strncpy(bu,name,255);
	get_system_cr3();
	i=openf(bu,&newp, 1);
    } else i=openf(name,&newp, 1);

    //printk("test %x\n",newp);
    //printk("test %x\n",newp);

    if (i!=1)
    {
        return -1;
//        disque_a.p->state=SYSTEM;
    }
    //printk("ouverture d'un fichier de %d",newp->Taille);
    buf = kalloc(newp->f12.taille);
    //printk("ouverture d'un fichier de %d",newp->Taille);

    readf(newp,buf,newp->f12.taille);

    i=user_process(buf,newp->f12.taille,console);

    proc = get_process(i);
    proc->parent=p;

    proc->signal_parent=block;


    closef(&newp);
    kfree(buf);
//    printk(" retour %d\n",i);

    return i;
}
