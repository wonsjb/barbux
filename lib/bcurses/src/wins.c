#include <mem.h>	//malloc
#include <stdio.h>	//NULL
#include <string.h>	//memset
#include <console.h>	//putchar
#include <ioctl.h>	//ioctl
#include <file.h>

#include <bcurses.h>

#include "wins.h"

WINDOW *stdscr=(WINDOW*)0;

struct win *stdwin=NULL;

WINDOW *initscr(void)
{
	int i;
	stdwin=(struct win*)malloc(sizeof(struct win));
	if (!stdwin)
		return NULL;
	stdwin->w.num=0;
	stdwin->w.cur_x=0;
	stdwin->w.cur_y=0;
	stdwin->w.max_x=80;
	stdwin->w.max_y=25;
	stdwin->w.flags=0;
	stdwin->w.height=0;
	stdwin->len=stdwin->w.max_x*stdwin->w.max_y;
	stdwin->cons=(struct pxl_t*)malloc(stdwin->len*sizeof(struct pxl_t));
	if (!stdwin->cons) {
		free(stdwin);
		stdwin=NULL;
		return NULL;
	}
	memset(stdwin->cons,0,stdwin->len*sizeof(struct pxl_t));
	for(i=0;i<stdwin->len;i++) {
		stdwin->cons[i].c=' ';
		stdwin->cons[i].color=COLOR_PAIR(0);
	}
	stdwin->cur_pair=0;
	stdwin->cur_color=7;
	stdwin->cur_attr=A_NORMAL;
	stdwin->line=(char*)malloc(1+stdwin->w.max_x*sizeof(char));
	if (!stdwin->line) {
		free(stdwin->cons);
		free(stdwin);
		stdwin=NULL;
		return NULL;
	}
	memset(stdwin->line,0,1+stdwin->w.max_x*sizeof(char));
	stdscr=&stdwin->w;
	ioctl(1,NOSCROLL,NULL);
	return stdscr;
}

int endwin(void)
{
	int i;
	if (!stdwin)
		return ERR;
	memset(stdwin->line,' ',stdwin->w.max_x*sizeof(char));
	stdwin->line[stdwin->w.max_x]='\0';
	write(1,"\033\007",3);
	for(i=0;i<stdwin->w.max_y;i++) {
		setxy(1,i+1);
		writestring(stdwin->line,stdwin->w.max_x);
	}
	setxy(1,1);
	free(stdwin->cons);
	free(stdwin->line);
	free(stdwin);
	stdscr=NULL;
	stdwin=NULL;
	ioctl(1,SCROLL,NULL);
	return OK;
}

bool isendwin(void)
{
	return stdscr?FALSE:TRUE;
}

int refresh(void)
{
	return wrefresh(stdscr);
}

#define is_valid(c)	((c>='0' && c<='9')||(c>='a' && c<='z'))

int wrefresh(WINDOW *win)
{
	int i,j,k,n;
	struct win *w=(struct win*)win;
	char mode='\007',low,hight;
	short attr=A_NORMAL;
	char color=COLOR_PAIR(0);
	char buf[2];
	buf[1]='\0';
	setxy(1,1);
	write(1,"\033\007",2);
	for(i=0;i<w->len-2;) {
		for(j=0;w->cons[i+j].attr==attr && w->cons[i+j].color==color;j++);
		do {
			n=j<win->max_x-i%win->max_x?j:win->max_x-i%win->max_x;
			for(k=0;k<n;k++)
				w->line[k]=w->cons[i+k].c;
			w->line[n]='\0';
			writestring(w->line,n);
			j-=n;
			i+=n;
		} while(j>0);
		attr=w->cons[i].attr;
		color=w->cons[i].color;
		mode=color;
		if (attr&A_REVERSE) {
			low=mode&0x0F;
			hight=mode>>4;
			mode=(low<<4)+hight;
		}
		if (attr&A_BLINK)
			mode|=0x80;
		if (attr&A_BOLD)
			mode|=0x08;
		if (attr&A_INVIS)
			mode=0;
		putchar('\033');
		putchar(mode);
//			write(1,"\033\001",2);
//		}
//		if (is_valid(buf[0]=(w->cons[i].c)))
//			writestring(buf,1);
//		else
//			write(1," ",1);
//		write(1,&w->cons[i].c,1);
	}
//	write(1,"\033\007",2);
	setxy(1,1);
	return OK;
}

int wnoutrefrsh(WINDOW *win)
{
	return wrefresh(win);
}

int doupdate()
{
	return refresh();
}
