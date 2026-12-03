#include <bcurses.h>
#include <string.h>
#include <stdio.h>

#include "bed.h"

int add_sl(int c);
void parse_sl(char *sl,int n);
int add_sch(int c);

bed_file current=NULL;
int current_pos=0;		//(pos curs)

void event_loop(void)
{
	int c;
	int mode=0;
	int n;
	/* 0 -> rien
	 * 1 -> status line
	 * 2 -> insertion
	 * 3 -> recherche
	 */
	curs_set(1);
	while((c=getch())) {
		switch (mode) {
			case 3 : //recherche
				mode=add_sch(c);
				continue;
				break;
			case 2 : //insertion
				mode=0;
				break;
			case 1 : //status line
				mode=add_sl(c);
				continue;
				break;
			case 0 : //normal
				n=get_li(current);
				switch(c) {
					case ':' :
						mode=1;
						add_sl(c);
						continue;
						break;
					case (int)'/' :
						if (!current)
							break;
						mode=3;
						add_sch(c);
						continue;
						break;
					case (int)'n' :
						if (!current)
							break;
						find_next(current);
						clear_scr();
						current_pos=aff_file(current);		
						break;
					case (int)'j' :
					case KEY_DOWN :
						if (!current)
							break;
						if (n==jump(current,1)) {
							beep();
							continue;
						}
						clear_scr();
						current_pos=aff_file(current);
						break;
					case (int)'k' :
					case KEY_UP :
						if (!current)
							break;
						if (n==jump(current,-1)) {
							beep();
							continue;
						}
						clear_scr();
						current_pos=aff_file(current);
						break;
					case KEY_NPAGE :
						if (!current)
							break;
						if (n==jump(current,LINES-3)) {
							beep();
							continue;
						}
						clear_scr();
						current_pos=aff_file(current);
						break;
					case KEY_PPAGE :
						if (!current)
							break;
						if (n==jump(current,3-LINES)) {
							beep();
							continue;
						}
						clear_scr();
						current_pos=aff_file(current);
						break;
					default:
						beep();
						break;
				}
				sldraw();
				slprintf("%s %d/%d",get_name(current),get_li(current),get_nbli(current));
				break;
			default :
				break;
		}
		move(0,current_pos);
	}
}

int add_sl(int c)
{
	static char sl[80];
	static int slp=0;
	if (!slp)
		memset(sl,0,sizeof(sl));
	if (c==27)
		slp=0;
	else if (c==KEY_ENTER || c==10) {
		memset(sl+slp,0,sizeof(sl)-slp*sizeof(char));
		sldraw();
		slprintf("%s",sl);
		parse_sl(sl,slp);
		slp=0;
	} else if (c==KEY_BACKSPACE) {
		if (slp>1)
			sl[--slp]='\0';
		else if (1==slp) {
			sldraw();
			return 0;
		} else
			beep();
		sldraw();
		slprintf("%s",sl);
		return 1;
	} else {
		sl[slp++]=(char)c;
		sldraw();
		slprintf("%s",sl);
		return 1;
	}
	return 0;
}

void parse_sl(char *sl,int n)
{
	int quit=0;
	int write=0;
	int force=0;
	int junk=-1;
	int i;
	bed_file b=NULL;
	for(i=0;i<n;i++)
		switch (sl[i]) {
			case ':' :
				break;
			case 'q' :
				quit=1;
				break;
			case 'w' :
				write=1;
				break;
			case '!' :
				force=1;
				break;
			case 'o' :
				if (i!=1) {
					sldraw();
					slprintf("o option is only compatible with itself, not with other options");
					i=n;
					break;
				}
				for(i++;sl[i] && sl[i]==' ';i++);
				b=open_file(sl+i);
				if (b) {
					close_file(current);
					current=b;
					clear_scr();
					current_pos=aff_file(current);
					slprintf("%s %d/%d",get_name(current),get_li(current),get_nbli(current));
				} else {
					sldraw();
					slprintf("Can't open %s",sl+i);
				}
				i=n;
				break;
			default:
				if (junk<0)
					junk=i;
				break;				
		}
	if (junk!=-1) {
		sldraw();
		slprintf("unknown meaning of %c",sl[junk]);
		return;
	}
	if (!force && quit && !write && is_modified(current)) {
		sldraw();
		slprintf("file modified, use ! to quit without saving");
		return;
	}
	if (write && is_modified(current))
		write_file(current);
	if ((quit && !is_modified(current)) || (quit && force && is_modified(current))) {
		close_file(current);
		die();
	}
}

int add_sch(int c)
{
	int l;
	static char sch[80];
	static int schp=0;
	if (!schp)
		memset(sch,0,sizeof(sch));
	if (c==27) {
		schp=0;
	} else if (c==KEY_ENTER || c==10) {
		memset(sch+schp,0,sizeof(sch)-schp*sizeof(char));
		sldraw();
		slprintf("%s",sch);
		set_search(current,sch+1,schp-1);
		if (!find_next(current)) {
			l=get_li(current);
			file_goto(current,0);
			if (!find_next(current))
				file_goto(current,l);
		}
		clear_scr();
		aff_file(current);
		schp=0;
	} else if (c==KEY_BACKSPACE) {
		if (schp>1)
			sch[--schp]='\0';
		else if (1==schp) {
			sldraw();
			return 0;
		} else
			beep();
		sldraw();
		slprintf("%s",sch);
		return 3;
	} else {
		sch[schp++]=(char)c;
		sldraw();
		slprintf("%s",sch);
		return 3;
	}
	return 0;
}
