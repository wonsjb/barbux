/**************************/
/* process.h              */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/





/************************************************************/
/* Structures                                               */
/************************************************************/
struct procinfo
{
  int pid;
  int uid;
  int priority;
  int time;
  int console;
  int state;
};


/*************************************************************/
/* Implementation des appels système                         */
/*************************************************************/


/* Ce fichier d'en tête gère les appels systèmes relatifs à la gestion de process */


// Exécute l'executable dans la console correspondante
int exec(char * file, int console, int block); // Appel système n°41

// Termine proprement un processus
int quit(); // Appel système n°42

// Tue un processus. Seul uid0 peut tuer un process d'uid differente
int kill(int uid); // Appel système n°43

// Donne l'ordre au processus de patienter sec secondes
int sleep(int sec); // Appel système n°44

// Donne l'ordre au processus de patienter usec micro-secondes
int usleep(int usec); // Appel système n°45

// Renvoie la dernière erreur générée par le process
int geterreur(char * erreur); // Appel système n°46

// Renvoie le numéro du processus
int getpid(); // Appel système n°47

// renvoie l'identifiant de l'utilisateur possedant le processus
int getuid(); // Appel système n°48

// Change l'identifiant de l'utilisateur.
int setuid(int uid); // Appel système n°49

// Permet d'ajouter incr à la priorité du process
int addpriority(int incr); // Appel système n°50

// pi = NULL: renvoie le nombre de process
// pi = procfinfo[] = remplit le tableau des infos de process
int getprocesses(struct procinfo * pi);

// Apparemment, ce machin permet d'attendre que le fils meure...
int wait_child();




