#ifndef _COLOR_H_
#define _COLOR_H_

#include <bool.h>

#define COLOR_BLACK	0
#define COLOR_RED	4
#define COLOR_GREEN	2
#define COLOR_YELLOW	6
#define COLOR_BLUE	1
#define COLOR_MAGENTA	5
#define COLOR_CYAN	3
#define COLOR_WHITE	7

int start_color(void);
int init_pair(short pair,short f,short b);
int init_color(short color,short r,short g,short b);
bool has_colors(void);
bool can_change_color(void);
int color_content(short color,short *r,short *g,short *b);
int pair_content(short pair,short *f,short *b);
int COLOR_PAIR(int);

#endif	/* _COLOR_H_ */
