#ifndef _MOVE_H_
#define _MOVE_H_

#include <bcurses.h>

int move(int y, int x);
int wmove(WINDOW *win, int y, int x);

#endif	/* _MOVE_H_ */
