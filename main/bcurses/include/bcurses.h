#ifndef _BCURSES_H_
#define _BCURSES_H_

#include <bool.h>

typedef struct window WINDOW;
typedef struct screen SCREEN;
typedef int attr_t;
typedef int chtype;

extern WINDOW *stdscr;

struct window {
	int num;		//numero de al fenetre
	int cur_x,cur_y;	//position du curseur
	int max_x,max_y;	//taille de la fenetre
	int flags;
	int height;		//heuteur de la fentre (pour le multi-fen)
};

struct screen {
	int num;		//numero de l ecran
	int max_x,max_y;	//taille de l ecran
	WINDOW *wins[32];	//fenetre de cet ecran
	WINDOW *focus;		//fenetre disposant du focus
};

#define LINES	stdscr->max_y
#define COLS	stdscr->max_x

#include <addch.h>
#include <addstr.h>
#include <attr.h>
#include <beep.h>
#include <color.h>
#include <getch.h>
#include <kernel.h>
#include <inopts.h>
#include <move.h>

/* trace *//*
void _tracef(const char *format, ...);
void _tracedump(const char *label, WINDOW *win);
char *_traceattr(attr_t attr);
char *_traceattr2(int buffer,chtype ch);
char *_nc_tracebits(void);
char *_tracechar(const unsigned char ch);
char *_tracechtype(chtype ch);
char *_tracechtype2(int buffer, chtype ch);
char *_tracemouse(const MEVENT *event);
void trace(const unsigned int param);
*/
/* add_wch *//*
int add_wch( const cchar_t *wch );
int wadd_wch( WINDOW *win, const cchar_t *wch );
int mvadd_wch( int y, int x, const cchar_t *wch );
int mvwadd_wch( WINDOW *win, int y, int x, const cchar_t *wch );
int echo_wchar( const cchar_t *wch );
int wecho_wchar( WINDOW *win, const cchar_t *wch );
*/
/* add_wchstr *//*
int add_wchstr(const cchar_t *wchstr);
int add_wchnstr(const cchar_t *wchstr, int n);
int wadd_wchstr(WINDOW * win, const cchar_t *wchstr);
int wadd_wchnstr(WINDOW * win, const cchar_t *wchstr, int n);
int mvadd_wchstr(int y, int x, const cchar_t *wchstr);
int mvadd_wchnstr(int y, int x, const cchar_t *wchstr, int n);
int mvwadd_wchstr(WINDOW *win, int y, int x, const cchar_t *wchstr);
int mvwadd_wchnstr(WINDOW *win, int y, int x, const cchar_t *wchstr, int n);
*/
/* addchstr *//*
int addchstr(const chtype *chstr);
int addchnstr(const chtype *chstr, int n);
int waddchstr(WINDOW *win, const chtype *chstr);
int waddchnstr(WINDOW *win, const chtype *chstr, int n);
int mvaddchstr(int y, int x, const chtype *chstr);
int mvaddchnstr(int y, int x, const chtype *chstr, int n);
int mvwaddchstr(WINDOW *win, int y, int x, const chtype *chstr);
int  mvwaddchnstr(WINDOW  *win,  int y, int x, const chtype *chstr, int n);
*/

/* addwstr *//*
int addwstr(const wchar_t *wstr);
int addnwstr(const wchar_t *wstr, int n);
int waddwstr(WINDOW *win, const wchar_t *wstr);
int waddnwstr(WINDOW *win, const wchar_t *wstr, int n);
int mvaddwstr(int y, int x, const wchar_t *wstr);
int mvaddnwstr(int y, int x, const wchar_t *wstr, int n);
int mvwaddwstr(WINDOW *win, int y, int x, const wchar_t *wstr);
int mvwaddnwstr(WINDOW *win, int y, int x, const wchar_t *wstr, int n);
*/
/* default_colors *//*
int use_default_colors(void);
int assume_default_colors(int fg, int bg);
*/
/* termattrs *//*
int baudrate(void);
char erasechar(void);
int erasewchar(wchar_t *ch);
bool has_ic(void);
bool has_il(void);
char killchar(void);
int killwchar(wchar_t *ch);
char *longname(void);
attr_t term_attrs(void);
chtype termattrs(void);
char *termname(void);
*/

/* bkgd *//*
void bkgdset(chtype ch);
void wbkgdset(WINDOW *win, chtype ch);
int bkgd(chtype ch);
int wbkgd(WINDOW *win, chtype ch);
chtype getbkgd(WINDOW *win);
*/
/* bkgrnd *//*
int bkgrnd( const cchar_t *wch);
int wbkgrnd( WINDOW *win, const cchar_t *wch);
void bkgrndset(const cchar_t *wch );
void wbkgrndset(WINDOW *win, const cchar_t *wch);
int getbkgrnd(cchar_t *wch);
int wgetbkgrnd(WINDOW *win, cchar_t *wch);
*/
/* border *//*
int border(chtype ls, chtype rs, chtype ts, chtype bs, chtype tl, chtype tr, chtype bl, chtype br);
int wborder(WINDOW *win, chtype ls, chtype rs, chtype ts, chtype bs, chtype tl, chtype tr, chtype bl, chtype br);
int box(WINDOW *win, chtype verch, chtype horch);
int hline(chtype ch, int n);
int whline(WINDOW *win, chtype ch, int n);
int vline(chtype ch, int n);
int wvline(WINDOW *win, chtype ch, int n);
int mvhline(int y, int x, chtype ch, int n);
int mvwhline(WINDOW *, int y, int x, chtype ch, int n);
int mvvline(int y, int x, chtype ch, int n);
int mvwvline(WINDOW *, int y, int x, chtype ch, int n);
*/
/* border_set *//*
int border_set(const cchar_t *ls, const cchar_t *rs,const cchar_t *ts, const cchar_t *bs,const cchar_t *tl, const cchar_t *tr,const cchar_t *bl, const cchar_t *br );
int wborder_set(WINDOW *win,const cchar_t *ls, const cchar_t *rs,const cchar_t *ts, const cchar_t *bs,const cchar_t *tl, const cchar_t *tr,const cchar_t *bl, const cchar_t *br);
int box_set(WINDOW *win,const cchar_t *verch,const cchar_t *horch);
int hline_set(const cchar_t *wch, int n);
int whline_set(WINDOW *win,const cchar_t *wch, int n);
int mvhline_set(int y, int x,const cchar_t *wch, int n);
int mvwhline_set(WINDOW *win,int y, int x,const cchar_t *wch, int n);
int vline_set(const cchar_t *wch, int n);
int wvline_set(WINDOW *win,const cchar_t *wch, int n);
int mvvline_set(int y, int x,const cchar_t *wch, int n);
int mvwvline_set(WINDOW *win,int y, int x,const cchar_t *wch, int n);
*/
/* clear *//*
int erase(void);
int werase(WINDOW *win);
int clear(void);
int wclear(WINDOW *win);
int clrtobot(void);
int wclrtobot(WINDOW *win);
int clrtoeol(void);
int wclrtoeol(WINDOW *win);
*/
/* outopts *//*
int clearok(WINDOW *win, bool bf);
int idlok(WINDOW *win, bool bf);
void idcok(WINDOW *win, bool bf);
void immedok(WINDOW *win, bool bf);
int leaveok(WINDOW *win, bool bf);
int setscrreg(int top, int bot);
int wsetscrreg(WINDOW *win, int top, int bot);
int scrollok(WINDOW *win, bool bf);
int nl(void);
int nonl(void);
*/
/* overlay *//*
int overlay(const WINDOW *srcwin, WINDOW *dstwin);
int overwrite(const WINDOW *srcwin, WINDOW *dstwin);
int copywin(const WINDOW *srcwin, WINDOW *dstwin, int sminrow,
int smincol, int dminrow, int dmincol, int dmaxrow,
int dmaxcol, int overlay);
*/
/* extend *//*
const char * curses_version(void);
int use_extended_names(bool enable);
*/
/* define_key *//*
int key_defined(const char *definition);
*/
/* terminfo *//*
int setupterm(char *term, int fildes, int *errret);
int setterm(char *term);
TERMINAL *set_curterm(TERMINAL *nterm);
int del_curterm(TERMINAL *oterm);
int restartterm(const char *term, int fildes, int *errret);
char *tparm(char *str, ...);
int tputs(const char *str, int affcnt, int (*putc)(int));
int putp(const char *str);
int vidputs(chtype attrs, int (*putc)(int));
int vidattr(chtype attrs);
int vid_puts(attr_t attrs, short pair, void *opts, int (*putc)(char));
int vid_attr(attr_t attrs, short pair, void *opts);
int mvcur(int oldrow, int oldcol, int newrow, int newcol);
int tigetflag(char *capname);
int tigetnum(char *capname);
char *tigetstr(char *capname);
*/
/* util *//*
char *unctrl(chtype c);
char *wunctrl(cchar_t *c);
char *keyname(int c);
char *key_name(wchar_t w);
void filter(void);
void use_env(bool f);
//int putwin(WINDOW *win, FILE *filep);
//WINDOW *getwin(FILE *filep);
int delay_output(int ms);
int flushinp(void);
*/
/* attr */
/* trace */
/* add_wch */
/* add_wchstr */
/* add_ch */
/* addchstr */
/* addstr */
/* addwstr */
/* default_colors */
/* default_colors */
/* beep */
/* bkgd */
/* bkgrnd */
/* border */
/* border_set */
/* inopts */
/* clear */
/* outopts */
/* overlay */
/* kernel */
/* extend */
/* define_key */
/* terminfo */
/* util */
/* delch */
/* deleteln */
/* initscr */

WINDOW *initscr(void);
int endwin(void);
bool isendwin(void);
//SCREEN *newterm(char *type, FILE *outfd, FILE *infd);
//SCREEN *set_term(SCREEN *new);
//void delscreen(SCREEN* sp);

/* window */
/* get_wch */
/* get_wstr */
/* getyx */
void getyx(WINDOW *win, int y, int x);
void getparyx(WINDOW *win, int y, int x);
void getbegyx(WINDOW *win, int y, int x);
void getmaxyx(WINDOW *win, int y, int x);
#define getmaxyx(w,y,x)	{y=w->max_y;x=w->max_x;}


/* getcchar */

/* mouse */
/* in_wch */
/* in_wchstr */
/* inch */
/* inchstr */
/* instr */
/* inwstr */
/* ins_wstr */
/* ins_wch */
/* insch */
/* insstr */
/* touch */
/* key_defined */
/* keybound */
/* keyok */
/* print */
/*refresh*/

int refresh(void);
int wrefresh(WINDOW *win);
int wnoutrefresh(WINDOW *win);
int doupdate(void);
int redrawwin(WINDOW *win);
int wredrawln(WINDOW *win,int beg_line,int num_lines);

#endif	/* _BCURSES_H_ */
