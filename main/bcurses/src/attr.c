#include <bcurses.h>

#include "wins.h"

int attroff(int attrs)
{
	return wattroff(stdscr,attrs);
}

int attron(int attrs)
{
	return wattron(stdscr,attrs);
}

int attrset(int attrs)
{
	return wattrset(stdscr,attrs);
}

int color_set(short color_pair_number,void* opts)
{
	return wcolor_set(stdscr,color_pair_number,opts);
}

int standend(void)
{
	return wstandend(stdscr);
}

int standout(void)
{
	return wstandout(stdscr);
}

int attr_get(attr_t *attrs,short *pair,void *opts)
{
	return wattr_get(stdscr,attrs,pair,opts);
}

int attr_off(attr_t attrs,void *opts)
{
	return wattr_off(stdscr,attrs,opts);
}

int attr_on(attr_t attrs,void *opts)
{
	return wattr_on(stdscr,attrs,opts);
}

int attr_set(attr_t attrs,short pair,void *opts)
{
	return wattr_set(stdscr,pair,attrs,opts);
}

int wattroff(WINDOW *win,int attrs)
{
	struct win *w=(struct win*)win;
	w->cur_attr&=~attrs;
	return OK;
}


int wattron(WINDOW *win,int attrs)
{
	struct win *w=(struct win*)win;
	w->cur_attr|=attrs;
	return OK;
}

int wattrset(WINDOW *win,int attrs)
{
	struct win *w=(struct win*)win;
	w->cur_attr=attrs;
	return OK;
}

int wcolor_set(WINDOW *win,short color_pair_number,void* opts)
{
	struct win *w=(struct win*)win;
	opts=opts;
	w->cur_color=COLOR_PAIR(color_pair_number);
	w->cur_pair=color_pair_number;
	return OK;
}

int wstandend(WINDOW *win)
{
	return wattrset(win,A_NORMAL);
}

int wstandout(WINDOW *win)
{
	return wattron(win,A_STANDOUT);
}

int wattr_get(WINDOW *win,attr_t *attrs,short *pair,void *opts)
{
	struct win *w=(struct win*)win;
	*attrs=w->cur_attr;
	*pair=w->cur_pair;
	opts=opts;
	return OK;
}

int wattr_off(WINDOW *win,attr_t attrs,void *opts)
{
	opts=opts;
	return wattroff(win,attrs);
}

int wattr_on(WINDOW *win,attr_t attrs,void *opts)
{
	opts=opts;
	return wattron(win,attrs);
}

int wattr_set(WINDOW *win,attr_t attrs,short pair,void *opts)
{
	if (wattrset(win,attrs)!=OK)
		return ERR;
	return wcolor_set(win,pair,opts);
}

int chgat(int n,attr_t attr,short color,const void *opts)
{
	return wchgat(stdscr,n,attr,color,opts);
}

int wchgat(WINDOW *win,int n,attr_t attr,short color,const void *opts)
{
	struct win *w=(struct win*)win;
	int i,shift;
	opts=opts;
	shift=win->cur_y*win->max_x;
	for(i=win->cur_x;n && i<win->max_x;i++,n--) {
		w->cons[shift+i].color=COLOR_PAIR(color);
		w->cons[shift+i].attr=attr;
	}
	return OK;
}

int mvchgat(int y,int x,int n,attr_t attr,short color,const void *opts)
{
	return mvwchgat(stdscr,y,x,n,attr,color,opts);
}

int mvwchgat(WINDOW *win,int y,int x,int n,attr_t attr,short color,const void *opts)
{
	if (wmove(win,y,x)!=OK)
		return ERR;
	return wchgat(win,n,attr,color,opts);
}

int PAIR_NUMBER(int);
