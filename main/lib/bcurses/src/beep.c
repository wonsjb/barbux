#include <bcurses.h>

#include "wins.h"

inline void flash_reverse_screen(void);

int beep(void)
{
	return flash();
}

int flash(void)
{
	flash_reverse_screen();
	wrefresh(stdscr);
	flash_reverse_screen();
	wrefresh(stdscr);
	return OK;
}

inline void flash_reverse_screen(void)
{
	int i;
	for(i=0;i<stdwin->len;i++)
		if (stdwin->cons[i].attr&A_REVERSE)
			stdwin->cons[i].attr&=~A_REVERSE;
		else
			stdwin->cons[i].attr|=A_REVERSE;
}
