#include <ioctl.h>
#include <stdio.h>

#include <bcurses.h>

#include "wins.h"

int cbreak(void);
int nocbreak(void);

int echo(void)
{
	ioctl(1,ECHO,NULL);
	return OK;
}

int noecho(void)
{
	ioctl(1,NOECHO,NULL);
	return OK;
}

int halfdelay(int tenths);
int intrflush(WINDOW *win, bool bf);

int keypad(WINDOW *win, bool bf)
{
	win=win;
	bf=bf;
	return ERR;
}

int meta(WINDOW *win, bool bf);
int nodelay(WINDOW *win, bool bf);
int raw(void)
{
	ioctl(1,NOBLOCK,NULL);
	return OK;
}

int noraw(void)
{
	ioctl(1,BLOCK,NULL);
	return OK;
}

void noqiflush(void);
void qiflush(void);
int notimeout(WINDOW *win, bool bf);
void timeout(int delay);
void wtimeout(WINDOW *win, int delay);
int typeahead(int fd);
