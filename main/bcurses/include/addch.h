#ifndef _ADDCH_H_
#define _ADDCH_H_

int addch(const chtype ch);
int waddch(WINDOW *win, const chtype ch);
int mvaddch(int y, int x, const chtype ch);
int mvwaddch(WINDOW *win, int y, int x, const chtype ch);
int echochar(const chtype ch);
int wechochar(WINDOW *win, const chtype ch);

/* line graphics -- extrait de ncurses.h */

extern chtype acs_map[];
//#define BCURSES_ACS(c)	(acs_map[(unsigned char)c])
#define BCURSES_ACS(c)		c

/* VT100 symbols begin here */
#define ACS_ULCORNER	BCURSES_ACS('l') /* upper left corner */
#define ACS_LLCORNER	BCURSES_ACS('m') /* lower left corner */
#define ACS_URCORNER	BCURSES_ACS('k') /* upper right corner */
#define ACS_LRCORNER	BCURSES_ACS('j') /* lower right corner */
#define ACS_LTEE	BCURSES_ACS('t') /* tee pointing right */
#define ACS_RTEE	BCURSES_ACS('u') /* tee pointing left */
#define ACS_BTEE	BCURSES_ACS('v') /* tee pointing up */
#define ACS_TTEE	BCURSES_ACS('w') /* tee pointing down */
#define ACS_HLINE	BCURSES_ACS('q') /* horizontal line */
#define ACS_VLINE	BCURSES_ACS('x') /* vertical line */
#define ACS_PLUS	BCURSES_ACS('n') /* large plus or crossover */
#define ACS_S1		BCURSES_ACS('o') /* scan line 1 */
#define ACS_S9		BCURSES_ACS('s') /* scan line 9 */
#define ACS_DIAMOND	BCURSES_ACS('`') /* diamond */
#define ACS_CKBOARD	BCURSES_ACS('a') /* checker board (stipple) */
#define ACS_DEGREE	BCURSES_ACS('f') /* degree symbol */
#define ACS_PLMINUS	BCURSES_ACS('g') /* plus/minus */
#define ACS_BULLET	BCURSES_ACS('~') /* bullet */
/* Teletype 5410v1 symbols begin here */
#define ACS_LARROW	BCURSES_ACS(',') /* arrow pointing left */
#define ACS_RARROW	BCURSES_ACS('+') /* arrow pointing right */
#define ACS_DARROW	BCURSES_ACS('.') /* arrow pointing down */
#define ACS_UARROW	BCURSES_ACS('-') /* arrow pointing up */
#define ACS_BOARD	BCURSES_ACS('h') /* board of squares */
#define ACS_LANTERN	BCURSES_ACS('i') /* lantern symbol */
#define ACS_BLOCK	BCURSES_ACS('0') /* solid square block */
/* These aren't documented, but a lot of System Vs have them anyway
 * (you can spot pprryyzz{{||}} in a lot of AT&T terminfo strings).
 * The ACS_names may not match AT&T's, our source didn't know them.
 */
#define ACS_S3		BCURSES_ACS('p') /* scan line 3 */
#define ACS_S7		BCURSES_ACS('r') /* scan line 7 */
#define ACS_LEQUAL	BCURSES_ACS('y') /* less/equal */
#define ACS_GEQUAL	BCURSES_ACS('z') /* greater/equal */
#define ACS_PI		BCURSES_ACS('{') /* Pi */
#define ACS_NEQUAL	BCURSES_ACS('|') /* not equal */
#define ACS_STERLING	BCURSES_ACS('}') /* UK pound sign */
/* Line drawing ACS names are of the form ACS_trbl, where t is the top, r
 * is the right, b is the bottom, and l is the left.  t, r, b, and l might
 * be B (blank), S (single), D (double), or T (thick).  The subset defined
 * here only uses B and S.
 */
#define ACS_BSSB	ACS_ULCORNER
#define ACS_SSBB	ACS_LLCORNER
#define ACS_BBSS	ACS_URCORNER
#define ACS_SBBS	ACS_LRCORNER
#define ACS_SBSS	ACS_RTEE
#define ACS_SSSB	ACS_LTEE
#define ACS_SSBS	ACS_BTEE
#define ACS_BSSS	ACS_TTEE
#define ACS_BSBS	ACS_HLINE
#define ACS_SBSB	ACS_VLINE
#define ACS_SSSS	ACS_PLUS

#endif
