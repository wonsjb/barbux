#include "console.h"

void pre_atoi(char * ptr) {
    while(*ptr > '9' || *ptr < '0') {
        *ptr = '0';
	*ptr ++;
    }
}
	
void conv_nom_to_ascii(char * car, char * val) {
    if(!strcmp(car, "Escape")) {
	//XXX Escape
	*val = 0;
    } else if(!strcmp(car, "ampersand")) {
	*val = '&';
    } else if(!strcmp(car, "eacute")) {
	*val = 'é';
    } else if(!strcmp(car, "quotedbl")) {
	*val = '\"';
    } else if(!strcmp(car, "apostrophe")) {
	*val = '\'';
    } else if(!strcmp(car, "parenleft")) {
	*val = '(';
    } else if(!strcmp(car, "minus")) {
	*val = '-';
    } else if(!strcmp(car, "egrave")) {
	*val = 'è';
    } else if(!strcmp(car, "underscore")) {
	*val = '_';
    } else if(!strcmp(car, "ccedilla")) {
	*val = 'ç';
    } else if(!strcmp(car, "agrave")) {
	*val = 'à';
    } else if(!strcmp(car, "parenright")) {
	*val = ')';
    } else if(!strcmp(car, "equal")) {
	*val = '=';
    } else if(!strcmp(car, "Delete")) {
	*val = 127;
    } else if(!strcmp(car, "Tab")) {
	// Tab
	*val = '\t';
    } else if(!strcmp(car, "dead_")) {
	// Touches mortes
	*val = 0;
    } else if(!strcmp(car, "dollar")) {
	*val = '$';
    } else if(!strcmp(car, "Return")) {
	*val = '\n';
    } else if(!strcmp(car, "Control")) {
	// Controle
	*val = 0;
    } else if(!strcmp(car, "ugrave")) {
	*val = 'ù';
    } else if(!strcmp(car, "twosuperior")) {
	// XXX je c pas
	*val = 0;
    } else if(!strcmp(car, "Shift")) {
	// Majuscule
	*val = 0;
    } else if(!strcmp(car, "asterisk")) {
	*val = '*';
    } else if(!strcmp(car, "comma")) {
	*val = ',';
    } else if(!strcmp(car, "semicolon")) {
	*val = ';';
    } else if(!strcmp(car, "colon")) {
	*val = ':';
    } else if(!strcmp(car, "exclam")) {
	*val = '!';
    } else if(!strcmp(car, "Shift")) {
	*val = 0;
    } else if(!strcmp(car, "Alt")) {
	*val = 0;
    } else if(!strcmp(car, "space")) {
	*val = ' ';
    } else if(!strcmp(car, "Caps_Lock")) {
	*val = 0;
    } else if(!strcmp(car, "less")) {
	*val = '<';
    } else if(!strcmp(car, "one")) {
	*val = '1';
    } else if(!strcmp(car, "two")) {
	*val = '2';
    } else if(!strcmp(car, "three")) {
	*val = '3';
    } else if(!strcmp(car, "four")) {
	*val = '4';
    } else if(!strcmp(car, "five")) {
	*val = '5';
    } else if(!strcmp(car, "six")) {
	*val = '6';
    } else if(!strcmp(car, "seven")) {
	*val = '7';
    } else if(!strcmp(car, "eight")) {
	*val = '8';
    } else if(!strcmp(car, "nine")) {
	*val = '9';
    } else if(!strcmp(car, "zero")) {
	*val = '0';
    } else if(!strcmp(car, "degree")) {
	*val = '°';
    } else if(!strcmp(car, "plus")) {
	*val = '+';
    } else if(!strcmp(car, "sterling")) {
	*val = '£';
    } else if(!strcmp(car, "percent")) {
	*val = '%';
    } else if(!strcmp(car, "mu")) {
	*val = 'µ';
    } else if(!strcmp(car, "question")) {
	*val = '?';
    } else if(!strcmp(car, "period")) {
	*val = '.';
    } else if(!strcmp(car, "slash")) {
	*val = '/';
    } else if(!strcmp(car, "section")) {
	*val = '§';
    } else if(!strcmp(car, "greater")) {
	*val = '>';
    } else if(!strcmp(car, "numbersign")) {
	*val = '#';
    } else if(!strcmp(car, "braceleft")) {
	*val = '{';
    } else if(!strcmp(car, "bracketleft")) {
	*val = '[';
    } else if(!strcmp(car, "bar")) {
	*val = '|';
    } else if(!strcmp(car, "backslash")) {
	*val = '\\';
    } else if(!strcmp(car, "at")) {
	*val = '@';
    } else if(!strcmp(car, "bracketright")) {
	*val = ']';
    } else if(!strcmp(car, "braceright")) {
        *val = '}';
    } else if(!strcmp(car, "currency")) {
	*val = '¤';
    } else {
	printf("%s inconnu\n", car);
    }
}


int parse_line(char * ligne, char * min, char * maj, char * altg) {
    char code[5] = "";
    char mn[19] = "";
    char mj[19] = "";
    char ag[19] = "";
    int i = 0;
    int keycode = 0;
    int len = stringnlen(70, ligne);
    int return_trouv;
    ligne[7] = 0;
    if(!strcmp(ligne,"keycode")) {
        memcopy(code, ligne+8, 3);
	code[3] = 0;
	pre_atoi(code);
        keycode += (code[0] - '0') * 100;
        keycode += (code[1] - '0') * 10;
        keycode += (code[2] - '0') * 1;
        return_trouv = 0;
	for(i = 0; i < len; i++) {
	    if(ligne[i] == ' ' || ligne[i] == '\t' || ligne[i] == '\n' || return_trouv) {
		if(ligne[i] == '\n') return_trouv = 1;
                ligne[i] = '\0';
	    }
	}
	strcopy(mn, ligne + 14);
	strcopy(mj, ligne + 31);
	strcopy(ag, ligne + 48);
	

	if(stringnlen(17, mn) == 1) {
	    min[keycode] = mn[0];
	} else if(stringnlen(17, mn) > 1) {
            conv_nom_to_ascii(mn, &(min[keycode]));
	}
	if(stringnlen(17, mj) == 1) {
	    maj[keycode] = mj[0];
	} else if(stringnlen(17, mj) > 1) {
            conv_nom_to_ascii(mj, &(maj[keycode]));
	}
	if(stringnlen(17, ag) == 1) {
	    altg[keycode] = ag[0];
	} else if(stringnlen(17, ag) > 1) {
            conv_nom_to_ascii(ag, &(altg[keycode]));
	}

	return (keycode + 1);
    } else if(ligne[0] == 'E' && ligne[1] == 'O' && ligne[2] == 'F') {
	return 0;
    } else {
	return -1;
    }
}

int parse_file(char * filename, char * min, char * maj,  char * altg) {
    int f, i, j, k;
    char lu;
    char ligne[70];
    i = 0;
    if((f = open(filename, 1)) == 0) {
	printf("Ouverture impossible\n");
        return 0;
    }
    do {
        j = 0;
        lu = 0;
        while(lu != '\n' && j<70) {
            read(f, &lu, 1);
	    ligne[j++] = lu;
	}
	for(k = j-1; k<70; k++) {
            ligne[k] = '\0';
	}
        i++;
    } while (parse_line(ligne, min, maj, altg));
    close(f);
    return i;
}

int main()
{
    char choix;
    char min[128];
    char maj[128];
    char altg[128];
    char inutile;
    int f,i;
    for(i = 0; i < 128; i++) {
        min[i] = 0;
	maj[i] = 0;
	altg[i] = 0;
    }
    printf("Choix du clavier :\n");
    printf("1. fr-latin1\n");
    printf("2. us-latin1\n");
    read(0, &choix, 1);
    switch(choix) {
    case '1':
	i = parse_file("/floppy/latin1.fr", min, maj, altg);
	break;
    case '2':
	i = parse_file("/floppy/latin1.us", min, maj, altg);
	break;
    default:
	printf("Choix incorrect\n");
	return -2;
    }
    keymap(min,maj,altg);
    return 0;
}
