#include <stdio.h>
#include <bcurses.h>

#include "string.h"
#include "print.h"

void print_logo(void)
{
	mvaddstr(11,38,"^_^");
	mvaddstr(12,38,"/|\\");
	mvaddstr(14,33,"Barbux EDitor");
	mvchgat(14,33,13,A_NORMAL,1,NULL);
	mvchgat(14,33,1,A_BOLD,0,NULL);
	mvchgat(14,40,2,A_BOLD,0,NULL);
	mvchgat(11,38,3,A_BLINK,0,NULL);
	mvchgat(12,38,3,A_BLINK,0,NULL);
}

void clear_scr(void)
{
	int i;
	char s[80];
	memset(s,' ',sizeof(s));
	for(i=0;i<LINES-2;i++)
		mvaddnstr(i,0,s,80);
	refresh();
}
