#ifndef _WINS_H_
#define _WINS_H_

struct win {
	WINDOW w;
	struct pxl_t {
		char c;		//caractere
		short attr;	//attribut
		char color;	//couleur
	} *cons;
	char cur_color;
	short cur_attr;
	short cur_pair;
	char *line;
	int len;	//max_x*max_y
};

extern struct win *stdwin;

#endif	/* _WINS_H_ */
