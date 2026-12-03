#include "commandes.h"
#include "console.h"
#include "file.h"
#include "string.h"

#define SIZECOMMANDE 255

static int Pos;
static char Commande[SIZECOMMANDE];
static char user[100];

char CurDir[255];

void Init();
void Login();
int loginaddchar(char c, char hidden);
void addchar(char c);
void ParseCommande();
void WritePrompt();
void Trim();
int ComCmp(char * Com);

int main()
{
  int i;

  printf("Barbux Shell v%d.%d\n\n\n", 0, 4);
  
  Init();

  Login();

  Pos = 0;
  Commande[0] = '\0';
  
  WritePrompt();

  while(1)
    {
      char c = getchar(1);
      addchar(c);
      }
}

void Init()
{
  CurDir[0] = '/';
  CurDir[1] = '\0';
}

void Login()
{
  char login[255];
  char pass[255];
  char c;
  int uid = -1;
  char fpass[500];
  int size;
  
  int f = open("/floppy/passwd", 1);
  if(f < 0)
    {
      printf("\033%cPas de fichier de passwords\033\007\n\n", 5*12+11);
      strcopy(user, "root");
      return;
    }

  size = read(f, fpass, 500);

  Pos = 0;
  
  while(uid == -1)
    {
      int fPos;
      Pos = 0;
      puts("Login: ");
      do
	{
	  c = getchar(1);
	}
      while(loginaddchar(c, 0)!=1);
      Commande[Pos] = '\0';
      strcopy(login, Commande);
      Pos = 0;
      puts("\n\nPassword: ");
      do
	{
	  c = getchar(1);
	}
      while(loginaddchar(c, 1)!=1);
      Commande[Pos] = '\0';
      strcopy(pass, Commande);
      Pos = 0;

      crypt(pass);

      fPos = 0;

      // Récup du pass...
      while(fPos < size)
	{
	  char curlogin[255];
	  char curpass[255];
	  char num[10];
	  int lpos = 0;
	  int ppos = 0;
	  int npos = 0;
	  while((fpass[fPos] !=':')&&(fPos < size))
	    {
	      curlogin[lpos] = fpass[fPos];
	      fPos++;
	      lpos++;
	      if(fPos >= size) break;
	    }
	  curlogin[lpos] = '\0';
	  fPos++;
	  while((fpass[fPos] !=':')&&(fPos < size))
	    {
	      curpass[ppos] = fpass[fPos];
	      fPos++;
	      ppos++;
	      if(fPos >= size) break;
	    }
	  curpass[ppos] = '\0';
	  fPos++;
	  while((fpass[fPos] !='\n')&&(fPos < size))
	    {
	      num[npos] = fpass[fPos];
	      fPos++;
	      npos++;
	      if(fPos >= size) break;
	    }
	  num[npos] = '\0';
	  fPos++;
	  
	  // Comparaison...
	  if((stringncmp(curlogin, login, 255))&&(stringncmp(curpass, pass, 255)))
	    {
	      // C'est bon!!!
	      uid = atoi(num);
	      break;
	    }
	}
      if(uid == -1)
	{
	  puts("\n\nAcces refuse\n");
	}
      else
	{
	  puts("\n\n");
	  strcopy(user, login);
	  setuid(uid);
	}
    }
}

int loginaddchar(char c, char hidden)
{
  // On fait les tests
  // Fin de commande?
  switch(c)
    {
    case '\n': return 1;
    case 127: 
      // Backspace
      if(Pos > 0)
	{
	  putchar(127);
	  Pos--;
	  Commande[Pos] = '\0';
	}
      break;
    default:
      if(hidden != 1) putchar(c);
      else putchar('*');
      if(Pos < SIZECOMMANDE - 1)
	{
	  Commande[Pos] = c;
	  Pos++;
	  Commande[Pos] = '\0';
	}
    }
  return 0;
}

void addchar(char c)
{
  // On fait les tests
  // Fin de commande?
  switch(c)
    {
    case '\n': ParseCommande(); break;
    case 127: 
      // Backspace
      if(Pos > 0)
	{
	  putchar(127);
	  Pos--;
	  Commande[Pos] = '\0';
	}
      break;
    default:
      putchar(c);
      if(Pos < SIZECOMMANDE - 1)
	{
	  Commande[Pos] = c;
	  Pos++;
	  Commande[Pos] = '\0';
	}
    }
}

void ParseCommande()
{
  putchar('\n');
  Trim();
  if(ComCmp("hello")) hello(Commande);
  if(ComCmp("getti")) cgettime(Commande);
  if(ComCmp("upti")) cuptime(Commande);
  if(ComCmp("open")) copen(Commande);
  if(ComCmp("exec")) cexec(Commande);
  if(ComnCmp("read",4)) cread(Commande);
  if(ComCmp("kill")) ckill(Commande);
  if(ComCmp("ls")) cls(Commande);
  if(ComCmp("cd")) ccd(Commande);
  if(ComCmp("cat")) ccat(Commande);
  if(ComCmp("mem")) cmem(Commande);
  if(ComCmp("ps")) cps(Commande);
  if(ComCmp("exit")) cquit(Commande);
  if(ComCmp("cls")) clear();
  if(ComCmp("wd")) cwd(Commande);
  if(ComCmp("touch")) ctouch(Commande);
  if(ComCmp("append")) cappend(Commande);
  putchar('\n');
  Pos = 0;
  Commande[0] = '\0';
  WritePrompt();
}

void WritePrompt()
{
  puts(user);
  puts("@barbux");
  puts(CurDir);
  puts(" # ");
}

void Trim()
{
  char t[SIZECOMMANDE];
  int p = 0; // Position sur la commande
  int pt = 0; // Position sur la commande trimmée
  char c; // charactère courant
  char ns = 0; // Besoin d'un espace?
  int i; // Incrémenteur
  // D'abord, on supprime les espaces éventuels
  for(i = 0; i < SIZECOMMANDE; i++)
    {
      c = Commande[p];
      if(c == '\0')
	{
	  t[pt] = '\0';
	  memcopy(Commande, t, SIZECOMMANDE*sizeof(char));	  
	  return;
	  // Fin!
	}
      else if(c == ' ')
	{
	  if(ns == 1)
	    {
	      // On affiche un espace
	      t[pt] = ' ';
	      // Et on en affichera plus
	      ns = 0;
	      // On incrémente
	      pt++;
	      p++;
	    }
	  else
	    {
	      // Inutile d'afficher l'espace
	      p++;
	    }
	}
      else
	{
	  // Dans tous les autres cas: on copie joyeusement
	  t[pt] = c;
	  ns = 1; // On aura besoin d'un espace la prochaine fois
	  pt++;
	  p++;
	}
    }
  t[SIZECOMMANDE-1] = '\0'; // Commande de fin, dans le cas d'une commande trop longue
  // Puis copie brute
  memcopy(Commande, t, SIZECOMMANDE*sizeof(char));
}

int ComCmp(char * Com)
{
  int i;
  for(i = 0; i < SIZECOMMANDE; i++)
    {
      if(Com[i] == '\0') return 1;
      if(Com[i] != Commande[i]) return 0;
    }
  return 0;
}

int ComnCmp(char * Com,int n)
{
  int i;
  for(i = 0; i < SIZECOMMANDE; i++)
    {
      if (i==n) return 1;
	if(Com[i] == '\0') return 1;
      if(Com[i] != Commande[i]) return 0;
    }
  return 0;
}
