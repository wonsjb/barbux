#include <bcurses.h>

#include "wins.h"

int move(int y, int x)
{
	return wmove(stdscr,y,x);
}

int wmove(WINDOW *win, int y, int x)
{
	if (y<0 || x<0)
		return ERR;
	if (y>=win->max_y || x>win->max_x)
		return ERR;
	win->cur_x=x;
	win->cur_y=y;
	return OK;
}
