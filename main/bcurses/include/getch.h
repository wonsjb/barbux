#ifndef _GETCH_H_
#define _GETCH_H_

int getch(void);
int wgetch(WINDOW *win);
int mvgetch(int y,int x);
int mvwgetch(WINDOW *win,int y,int x);
int ungetch(int ch);
int has_key(int ch);

#endif	/* _GETCH_H_ */
