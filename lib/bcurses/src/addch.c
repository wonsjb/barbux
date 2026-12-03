#include <bcurses.h>

#include "wins.h"

int addch(const chtype ch)
{
	return waddch(stdscr,ch);
}

int waddch(WINDOW *win,const chtype ch)
{
	int i;
	struct win *w=(struct win*)win;
	if ((char)ch=='\t') {
		for(i=0;i<8-win->cur_x%8;i++) {
			w->cons[win->cur_x+win->max_x*win->cur_y].c=' ';
			if (win->cur_x>=win->max_x) {
				win->cur_y++;
				win->cur_x=0;
			}
			if (win->cur_y>=win->max_y) {
				win->cur_y=win->max_y;
				return ERR;
			}
		}
	} else {
		w->cons[win->cur_x+win->max_x*win->cur_y].c=(char)ch;
		if (win->cur_x>=win->max_x) {
			win->cur_y++;
			win->cur_x=0;
		}
		if (win->cur_y>=win->max_y) {
			win->cur_y=win->max_y;
			return ERR;
		}
	}
	return OK;
}

int mvaddch(int y, int x, const chtype ch)
{
	return mvwaddch(stdscr,y,x,ch);
}

int mvwaddch(WINDOW *win, int y, int x, const chtype ch)
{
	if (wmove(win,y,x)!=OK)
		return ERR;
	return waddch(win,ch);
}

int echochar(const chtype ch)
{
	return waddch(stdscr,ch);
}

int wechochar(WINDOW *win, const chtype ch)
{
	return waddch(win,ch);
}

chtype acs_map[256] = {
/*  0*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*  8*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 16*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 24*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 32*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 40*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 48*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 56*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 64*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 72*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 80*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 88*/	0,	0,	0,	0,	0,	0,	0,	0,	
/* 96*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*104*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*112*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*120*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*128*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*136*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*144*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*152*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*160*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*168*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*176*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*184*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*192*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*200*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*208*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*216*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*224*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*232*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*240*/	0,	0,	0,	0,	0,	0,	0,	0,	
/*248*/	0,	0,	0,	0,	0,	0,	0,	0,	
};
