#include <stdio.h>
#include <bstdarg.h>
#include "string.h"
#include <bcurses.h>

#include "panic.h"
#include "sl.h"

#define clear_sl()	memset(sl,' ',80);
#define print_sl()	{mvaddnstr(LINES-1,0,sl,80);refresh();}

static char sl[80];

void sldraw(void)
{
	int i;
	for(i=0;i<COLS;i++)
		mvaddch(LINES-2,i,'_');
	mvchgat(LINES-2,0,-1,A_NORMAL,2,NULL);
	clear_sl();
	print_sl();
}

void sldprintf(char *fmt,...)
{
	va_list arg;
	clear_sl();
	va_start(arg,fmt);
	vsprintf(sl,fmt,arg);
	va_end(arg);
	print_sl();
}

void slcprintf(char *fmt,...)
{
	va_list arg;
	char s[80];
	int n;
	clear_sl();
	va_start(arg,fmt);
	n=vsprintf(s,fmt,arg);
	va_end(arg);
	memcpy(sl+40-(n>>1),s,n);
	print_sl();
}

void slfprintf(char *fmt,...)
{
	va_list arg;
	char s[80];
	int n;
	clear_sl();
	va_start(arg,fmt);
	n=vsprintf(s,fmt,arg);
	va_end(arg);
	memmove(sl+80-n,s,n);
	print_sl();
}

