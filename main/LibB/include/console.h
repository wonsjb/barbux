/**************************/
/* console.h              */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/


#ifndef __CONSOLE_HEADER_FILE
#define __CONSOLE_HEADER_FILE
#include <stdio.h>

// TODO: vérifier les appels systèmes avec un $$


/* Ce fichier d'en-tête gère les appels systèmes relatifs à la console */


// Envoie un caractère à la position courante dans la console courante
void putchar(char c);

// Envoie le prochain caractère situé dans le buffer clavier de la console courante
char getc();
char getchar(int block);

// Créé une nouvelle console. Renvoie l'identifiant de la console
// $$ paramètre numéro d'écran???
int console_create();

int setxy(int x, int y);

int getconsole();

int writestring(char * data, int nb);

// Nettoie la console en cours
void clear();

int keymap(char * min, char * maj, char * altg);

extern FILE * stdin;
extern FILE * stdout;
extern FILE * stderr;




#endif
