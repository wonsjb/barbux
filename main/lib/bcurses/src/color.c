#include <string.h>

#include <color.h>

struct color_pair {
	short fg;
	short bg;
	char code;
};

struct color_pair color_pairs[256];

bool color_is_started=FALSE;

int start_color(void)
{
	if (has_colors()) {
		memset(color_pairs,COLOR_BLACK,sizeof(color_pairs));
		color_pairs[0].fg=COLOR_WHITE;
		color_pairs[0].fg=COLOR_BLACK;
		color_pairs[0].code='\007';
		color_is_started=TRUE;
		return OK;
	} else
		return ERR;
}

int init_pair(short pair, short f, short b)
{
	//b , f -> couleurs de base connues ...
	if (has_colors() && pair>0 && pair<256) {
		color_pairs[pair].fg=f;
		color_pairs[pair].bg=b;
		color_pairs[pair].code=f+(b<<4);
		return OK;
	} else
		return ERR;
}

int init_color(short color, short r, short g, short b)
{
	return ERR;
}

bool has_colors(void)
{
	return TRUE;
}

bool can_change_color(void)
{
	return FALSE;
}

int color_content(short color, short *r, short *g, short *b)
{
	return ERR;
}

int pair_content(short pair, short *f, short *b)
{
	if (has_colors() && pair>=0 && pair<256) {
		if (f)
			*f=color_pairs[pair].fg;
		if (b)
			*b=color_pairs[pair].bg;
		return OK;	
	} else
		return ERR;
}

int COLOR_PAIR(int pair)
{
	if (has_colors() && pair>0 && pair<256)
		return color_pairs[pair].code;
	else
		return '\007';
}
