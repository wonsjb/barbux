#ifndef __BARBUX_LIBC_TERMCAP_H_
#define __BARBUX_LIBC_TERMCAP_H_


#define NCURSES_OSPEED short

extern char PC;
extern char * UP;
extern char * BC;
extern NCURSES_OSPEED ospeed;

extern char * tgetstr (char *, char **);
extern char * tgoto (const char *, int, int);
extern int tgetent (char *, const char *);
extern int tgetflag (char *);
extern int tgetnum (char *);
extern int tputs (const char *, int, int (*)(int));


#endif

