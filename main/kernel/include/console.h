/* $Id: console.h,v 1.5 2006/10/08 22:22:50 rmp91 Exp $ */


#ifndef __BARBUX_CONSOLE_HEADER_FILE
#define __BARBUX_CONSOLE_HEADER_FILE

#define BUFFER_SIZE 10

#include<file.h>
#include <btypes.h>
struct fichier;

typedef struct console
{
    int x;
    int y;
    char * video;
    char * couleur;
    struct console * prev;
    struct console * suiv;
    int numero;
    char buffer_clavier[BUFFER_SIZE];
    int touche_in_buffer;
    int pos_lire;
    int pos_ecrire;
    int wait;
    char current_couleur;
    struct process * pending;
    int owner;
    struct process * read_bloc;
    int bloc;
    int echo;
    int scroll;
    file clavier;
} console; 


int putchar(int i,char ch);
int flush_console(console * c);
int clear_console(int i);
void copy2video(char * buffer,char * couleur);
void cursorxy(int x,int y);
void printxy(char c,int x,int y,char color);
int putchar_clavier(char car,int i);

int printk(const char *fmt, ...);
int printk_r(const char *fmt, ...);
void init_video();
void clear(void);
void init_console();
int text(int i,char* a);

void init_clavier();
int set_console_xy(int i,int x,int y);

ssize_t user_console_read(char * buffer,ssize_t nb,struct fichier * fich);
ssize_t user_console_write(const char * buffer,ssize_t nb,struct fichier * fich);
int user_console_ioctl(int call,void * param,struct fichier * fich);
int user_console_close(struct fichier * fich);

void init_console_drivers();
console * get_console(int i);

/* Set to 1 when we can use printk() */
extern int console_initialized;

/* Very low level funcs. Use only if no console */
/* Basic clear video memory */
void early_clear ();
/* Basic print string @ (0,0). Interpret only '\n', cannot scroll */
void early_console_init(void);
void early_print (const char *str);
int early_printk (const char *fmt, ...);

#endif
