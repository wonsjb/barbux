#include <console.h>	//getc

#include <bcurses.h>

#include "wins.h"

#define KEY_QUEUE_MAX_LEN	128

int key_queue[KEY_QUEUE_MAX_LEN];
int key_cur=-1;

int getch(void)
{
	return wgetch(stdscr);
}

int wgetch(WINDOW *win)
{
	win=win;
	if (key_cur>-1)
		return key_queue[key_cur--];
	return (int)getc();
}

int mvgetch(int y,int x)
{
	return mvwgetch(stdscr,y,x);
}

int mvwgetch(WINDOW *win,int y,int x)
{
	if (wmove(win,y,x)!=OK)
		return ERR;
	return wgetch(win);
}

int ungetch(int ch)
{
	if (key_cur>=KEY_QUEUE_MAX_LEN-1)
		return ERR;
	key_cur++;
	key_queue[key_cur]=ch;
	return OK;
}

int has_key(int ch)
{
	ch=ch;
	return ERR;
}
