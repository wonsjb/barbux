#include <bcurses.h>

#include "wins.h"

int addstr(const char *str)
{
	return waddstr(stdscr,str);
}

int waddstr(WINDOW *win,const char *str)
{
	return waddnstr(win,str,-1);
}

int mvaddstr(int y,int x,const char *str)
{
	return mvwaddstr(stdscr,y,x,str);
}

int mvwaddstr(WINDOW *win,int y,int x,const char *str)
{
	if (wmove(win,y,x)!=OK)
		return ERR;
	return waddstr(win,str);
}

int addnstr(const char *str,int n)
{
	return waddnstr(stdscr,str,n);
}

int waddnstr(WINDOW *win,const char *str,int n)
{
	struct win *w=(struct win*)win;
	int im,shift;
	shift=win->cur_y*win->max_x;
	for(;*str && n && win->cur_x<win->max_x;str++,n--) {
		if (*str=='\t') {
			im=win->cur_x+8-win->cur_x%8;
			im=im<win->max_x?im:win->max_x;
			for(;win->cur_x<im && n ;win->cur_x++,n--) {
				w->cons[shift+win->cur_x].c=' ';
				w->cons[shift+win->cur_x].color=w->cur_color;
				w->cons[shift+win->cur_x].attr=w->cur_attr;
			}
		} else {
			w->cons[shift+win->cur_x].c=*str;
			w->cons[shift+win->cur_x].color=w->cur_color;
			w->cons[shift+win->cur_x].attr=w->cur_attr;
			win->cur_x++;
		}
	}
	return OK;
}

int mvaddnstr(int y,int x,const char *str,int n)
{
	return mvwaddnstr(stdscr,y,x,str,n);
}

int mvwaddnstr(WINDOW *win,int y,int x,const char *str,int n)
{
	if (wmove(win,y,x)!=OK)
		return ERR;
	return waddnstr(win,str,n);
}
