// Commandes

// Fichier de commandes, qui exécute les commandes parsées par le shell

#include "console.h"
#include "file.h"
#include "string.h"
#include "process.h"

extern char CurDir[255];

void Erreur(int Num, char * Message);
int getparam(char * string, int n, char * out);

void hello(char * com)
{
  char * test;
  test = (char*)malloc(50);
  printf("Le pointeur malloqué est en %p\n", test);
  memcopy(test, "Bonjour, je suis le shell de Barbux\n", 40);
  puts(test);
  mfree(test);
}

void cgettime(char * com)
{
  printf("Temps de vie du shell: %d s\n", gettime());
}

void cuptime(char * com)
{
  printf("uptime: %d s\n", uptime());
}

void copen(char * com)
{
    int i = openf("/fille", 1);
    printf("open a revoye %d !\n",i);
    return;
}

void cread(char * com)
{
    int i,e;
    char buf[1050];
    char param[255];
    if((e = getparam(com, 1, param)) > 0)
      {
	int j;
	j = atoi(param);
	i=readf(j,buf,1050);
	printf("read de %d : valeur renvoye : %d\n",j,i);
	writestring(buf, i);
      }
    else
      {
	if(e == -1) Erreur(1, "");
	else if(e == 0) Erreur(1, "Parametre numérique requis");
      }
}

void cexec(char * com)
{
    int i,e;
    char buf[1050];
    char param[255];
    char param2[255];
    if((e = getparam(com, 1, param)) > 0)
      {
	int c;
	int block;
	char file[255];
	char Buffer[1000];
	strcopy(file, CurDir);
	// Faut-il rajouter un / après? Ah ah!!
	if(file[strlen(file)-1] != '/')
	  {
	    stringcat(file, "/");
	  }
	stringcat(file, param);
	if((e = getparam(com, 2, param2)) > 0)
	  {
	    if(stringncmp("new", param2, 5) == 1)
	      {
		puts("Nouvelle console...\n");
		c = console_create();
		block = 0;
	      }
	    else
	      {
		c = getconsole();
		block = 1;
	      }
	  }
	else
	  {
	    c = getconsole();
	    block = 1;
	  }
	exec(file, c, block);
      }
    else
      {
	if(e == -1) Erreur(1, "");
	else if(e == 0) Erreur(1, "Nom de l'executable requis");
      }
    /*    int i;
    i=exec("/user",0);
    printf("Lancement de user : process numero %d\n",i);*/
}

void ckill(char * com)
{
  int e;
  char param[255];
  if((e = getparam(com, 1, param)) > 0)
    {
      int j = atoi(param);
      if(j < 100)
	{
	  Erreur(2, "pid < 100");
	}
      else
	{
	  printf("On tue le processus %d\n", j);
	  kill(j);
	}
    }
  else
    {
	if(e == -1) Erreur(1, "");
	else if(e == 0) Erreur(1, "Parametre numérique requis");
    }
}

void cls(char * com)
{
  fichier12 f12[5];
  int f = openf(CurDir, 1);
  if(f == ERR_NODISK) Erreur(4, "Pas de disquette");
  else if(f == ERR_NOFAT) Erreur(4, "Disquette non Fat12");
  else if(f == ERR_FNOF) Erreur(4, "Fichier non trouvé");
  else if(f == ERR_FLIMIT) Erreur(4, "Trop de fichiers ouverts");
  else if(f == ERR_INVFILE) Erreur(4, "Nom de fichier invalide");
  else if(f == -6) Erreur(4, "Plus de Vortex libres");
  else 
    {
      int Taille = 0;
      int Nombre = 0;
      int NbFLus = 1;
      int nbl;
      //f12 = (fichier12*)malloc(NbFLus*sizeof(fichier12));
      while((nbl = readf(f, (char *)(f12), NbFLus*sizeof(fichier12))) >= 1)
	{
	  int j;
	  nbl = nbl / sizeof(fichier12);
	  for(j = 0; j < nbl; j++)
	    {
	      // On prépare la ligne d'affichage
	      char Ligne[255];
	      int Pos;
	      int i;

	      Pos = sprintf(Ligne, "\033%c", 11);
	      strcopy(&Ligne[Pos], f12[j].nom);
	      Pos = stringnlen(200, Ligne);
	      if(!f12[j].lfn) 
		{
		  strcopy(&Ligne[Pos], f12[j].ext);
		}
	      // On met la taille
	      for(i = Pos; i < 17; i++)
		{
		  Ligne[i] = ' ';
		}
	      Pos = 17 + sprintf(&Ligne[17], "\033\007%d", f12[j].taille);
	      for(i = Pos; i < 27; i++)
		{
		  Ligne[i] = ' ';
		}
	      sprintf(&Ligne[27], "%d/%d/%d\n", f12[j].datemodif.jour, f12[j].datemodif.mois, f12[j].datemodif.annee);
	      puts(Ligne);
	      Taille += f12[j].taille;
	      Nombre++;
	    }
	}
      //mfree(f12);
      closef(f);
      printf("     Total: %d fichiers\n", Nombre);
      printf("            %d octets\n", Taille);
    }
}

void ccd(char * com)
{
  char param[255];
  int e;
  if(getparam(com, 1, param) > 0)
    {
      // Est-ce un cd ..?
      if(stringncmp("..", param, 3))
	{
	  // On supprime une rangée de /, si on peut
	  int n = strlen(CurDir);
	  if(n>1)
	    {
	      do
		{
		  n--;
		}
	      while(CurDir[n] != '/');
	      CurDir[n+1] = '\0';
	    }
	  n = strlen(CurDir);
	  if(n>1)
	    {
	      CurDir[n-1] = '\0';
	    }
	}
      else
	{
	  fichier12 f12;
	  int f = openf(CurDir, 1);
	  if(f == ERR_NODISK) Erreur(4, "Pas de disquette");
	  else if(f == ERR_NOFAT) Erreur(4, "Disquette non Fat12");
	  else if(f == ERR_FNOF) Erreur(4, "Fichier non trouvé");
	  else if(f == ERR_FLIMIT) Erreur(4, "Trop de fichiers ouverts");
	  else if(f == ERR_INVFILE) Erreur(4, "Nom de fichier invalide");
	  else 
	    {
	      int Taille = 0;
	      int Nombre = 0;
	      while(readf(f, (char *)&f12, sizeof(f12)) >= 1)
		{
		    
		    // On prépare la ligne d'affichage
		  if(stringncmp(f12.nom, param, 255))
		    {
		      // C'est bon! On a un nom! Vérifions qu'il s'agit d'une directory
		      if(f12.attributs&0x10)
			{
			  // C'est bien une directory, on change, après avoir vérifié la présence d'un /
			    
			  if(CurDir[strlen(CurDir)-1] != '/')
			    {
			      stringcat(CurDir, "/");
			    }
			  stringcat(CurDir, param);
			  closef(f);
			  return;
			}
		      else
			{
			  puts("Ce fichier n'est pas un répertoire");
			}
		    }
		}
	      puts("Fichier non trouvé\n");
	      closef(f);
	    }
	}
    }
}

void ccat(char * com)
{
  char param[255];
  int f;
  int out;
  if(getparam(com, 1, param) > 0)
    {
      char file[255];
      char Buffer[1000];
      strcopy(file, CurDir);
      // Faut-il rajouter un / après? Ah ah!!
      if(file[strlen(file)-1] != '/')
	{
	  stringcat(file, "/");
	}
      stringcat(file, param);
      puts("On ouvre le fichier ");
      puts(file);
      puts("\n");
      f = openf(file, 1);
      if(f == ERR_NODISK) Erreur(4, "Pas de disquette");
      else if(f == ERR_NOFAT) Erreur(4, "Disquette non Fat12");
      else if(f == ERR_FNOF) Erreur(4, "Fichier non trouvé");
      else if(f == ERR_FLIMIT) Erreur(4, "Trop de fichiers ouverts");
      else if(f == ERR_INVFILE) Erreur(4, "Nom de fichier invalide");
      else 
	{
	  while((out = readf(f, Buffer, 800)) > 0)
	    {
	      writestring(Buffer, out);
	    }
	  closef(f);
	}
      
    }
  else
    {
      Erreur(1, "");
    }
}

void cmem(char * com)
{
  int Mem = getmemalloc();
  printf("Memoire: %d pages allouees, soit %d ko alloues\n", Mem, Mem*4);
}

void cps(char * com)
{
  int NbMem = getprocesses(0x0);
  struct procinfo pi[15];
  char String[70];
  int i;
  
  // On récup les infos
  getprocesses(pi);

  puts("Liste des processus:\n");
  puts("pid  uid  priority time console state\n\n");

  for(i = 0; i < NbMem; i++)
    {
      if(pi[i].console < 0 || pi[i].console > 100)
	{
	  printf("%d  %d    %d      %d   x  ", pi[i].pid, pi[i].uid, pi[i].priority, pi[i].time);
	}
      else
	{
	  printf("%d  %d    %d      %d   %d  ", pi[i].pid, pi[i].uid, pi[i].priority, pi[i].time, pi[i].console);	  
	}
      switch(pi[i].state)
	{
	case 0: puts("RUNNING\n");break;
	case 1: puts("STOPPED\n");break;
	case 2: puts("SLEEPING\n");break;
	case 3: puts("SYSTEM\n");break;
	case 4: puts("MORT\n");break;
	}
    }
}

void cquit(char * com)
{
  puts("Au revoir...\n");
  quit();
}

void cwd(char * com)
{
  puts(CurDir);
  puts("\n");
}

void ctouch(char * com)
{
  char param[255];
  int f;
  int out;
  if(getparam(com, 1, param) > 0)
    {
      char file[255];
      strcopy(file, CurDir);
      // Faut-il rajouter un / après? Ah ah!!
      if(file[strlen(file)-1] != '/')
	{
	  stringcat(file, "/");
	}
      stringcat(file, param);
      f = openf(file, 2);
      closef(f);
    }
  else
    {
      Erreur(1, "");
    } 
}

void cappend(char * com)
{
  char param[255];
  if(getparam(com, 1, param) > 0)
    {
      char file[255];
      int f;
      strcopy(file, CurDir);
      // Faut-il rajouter un / après? Ah ah!!
      if(file[strlen(file)-1] != '/')
	{
	  stringcat(file, "/");
	}
      stringcat(file, param);
      f = openf(file, 1);
      if(f == ERR_NODISK) Erreur(4, "Pas de disquette");
      else if(f == ERR_NOFAT) Erreur(4, "Disquette non Fat12");
      else if(f == ERR_FNOF) Erreur(4, "Fichier non trouvé");
      else if(f == ERR_FLIMIT) Erreur(4, "Trop de fichiers ouverts");
      else if(f == ERR_INVFILE) Erreur(4, "Nom de fichier invalide");
      else
	{
	  printf("Fichier ouvert\n");
	  if(getparam(com, 2, param) > 0)
	    {
	      printf("Ajout du mot\n");
	      writef(f, param, strlen(param));
	    }
	  closef(f);
	}
    }
}

/*************************************/
/* Fonctions utilitaires             */
/*************************************/

int getparam(char * string, int n, char * out)
{
  // On cherche le nième paramètre
  int p = 0;
  int o = 0;
  while(n > 0)
    {
      while(string[p] != ' ')
	{
	  if(string[p] == '\0')
	    {
	      out[0] = '\0';
	      return -1;
	    }
	  p++;
	}
      while(string[p] == ' ')
	{
	  if(string[p] == '\0')
	    {
	      out[0] = '\0';
	      return -1;
	    }
	  p++;
	}
      n--;
    }
  while((string[p] != ' ') && (string[p] != '\0'))
    {
      out[o] = string[p];
      o++;
      p++;
    }
  out[o] = '\0';
  return o;
}

void Erreur(int Num, char * Message)
{
  switch(Num)
    {
    case 0: break;
    case 1: puts("Parametre requis"); break;
    case 2: puts("Mauvais paramètre"); break;
    case 3: puts("Autorisation refusée"); break;
    case 4: puts("Erreur disque"); break;
    }

  if(Num == 0)
    {
      if(Message[0] == '\0') puts("Erreur non documentée\n");
      else
	{
	  puts(Message);
	  puts("\n");
	}
    }
  else
    {
      if(Message[0] == '\0') puts("\n");
      else
	{
	  puts(" : ");
	  puts(Message);
	  puts("\n");
	}
    }
}

