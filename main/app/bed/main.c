#include <../../LibB/include/string.h>	//printf

#include <bcurses.h>

#include "version.h"
#include "bed.h"

//int main(int argc,char **argv)
int main(void)
{
	int i,maxx,maxy;
//	char *arg;
	temps t;
	bed_mem_init();
	t=temps_new();
//	printf("bed %s  %2d/%2d/%2d at %2d:%2d:%2d\n",get_version(),temps_get_jour(t),temps_get_mois(t),temps_get_annee(t),temps_get_heure(t),temps_get_minute(t),temps_get_seconde(t));
/*	if (!parse_cl(argc,argv)) {
		parse_cl_help();
		return 0;
	}
	if(parse_cl_has_opt("help")) {
		parse_cl_help();
		parse_cl_end();
		return 0;
	}
	for(arg=parse_cl_get_arg(i=1);arg!=NULL;arg=parse_cl_get_arg(++i))
		printf("Argument %d %s\n",i,arg);*/
	start_color();
	initscr();
	raw();
	noecho();
	curs_set(0);
	keypad(stdscr,TRUE);
	getmaxyx(stdscr,maxy,maxx);
	if (maxy<25 || maxx<80)
	{
		endwin();
		printf("%dx%d < 80x25 :(\n",maxx,maxy);
		return 1;
	}
	init_pair(1,COLOR_CYAN,COLOR_BLACK);
	init_pair(2,COLOR_BLUE,COLOR_BLACK);
	init_pair(3,COLOR_WHITE,COLOR_GREEN);
	sldraw();
	slcprintf("bed %s",get_version());
	print_logo();
	refresh();
	i=1;
/*	while((arg=(parse_cl_get_arg(i++))))
	{
		f=open_file(arg);
		clear_scr();
		aff_file(f);
		event_loop(f);
		close_file(f);
	}*/
	event_loop();
	endwin();
//	parse_cl_end();
	temps_free(t);
	bed_free_all();
	return 0;
}

extern void __Exit(void);

void die(void)
{
	clear_scr();
	curs_set(1);
	endwin();
	parse_cl_end();
	bed_free_all();
	__Exit();
}
