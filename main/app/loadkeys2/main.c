#include "console.h"

void pre_atoi(char * ptr) {
    while(*ptr > '9' || *ptr < '0') {
        *ptr = '0';
	*ptr ++;
    }
}
	
void conv_nom_to_ascii(char * car, char * val) {
    if(!strncmp(car, "Escape", 6)) {
	//XXX Escape
	*val = 0;
    } else if(!strncmp(car, "ampersand", 9)) {
	*val = '&';
    } else if(!strncmp(car, "eacute", 6)) {
	*val = 'é';
    } else if(!strncmp(car, "quotedbl", 9)) {
	*val = '\"';
    } else if(!strncmp(car, "apostrophe", 10)) {
	*val = '\'';
    } else if(!strncmp(car, "parenleft", 9)) {
	*val = '(';
    } else if(!strncmp(car, "minus", 5)) {
	*val = '-';
    } else if(!strncmp(car, "egrave", 6)) {
	*val = 'è';
    } else if(!strncmp(car, "underscore", 10)) {
	*val = '_';
    } else if(!strncmp(car, "ccedilla", 8)) {
	*val = 'ç';
    } else if(!strncmp(car, "agrave", 6)) {
	*val = 'à';
    } else if(!strncmp(car, "parenright", 10)) {
	*val = ')';
    } else if(!strncmp(car, "equal", 5)) {
	*val = '=';
    } else if(!strncmp(car, "Delete", 6)) {
	*val = 127;
    } else if(!strncmp(car, "Tab", 3)) {
	// Tab
	*val = '\t';
    } else if(!strncmp(car, "dead_", 5)) {
	// Touches mortes
	*val = 0;
    } else if(!strncmp(car, "dollar", 6)) {
	*val = '$';
    } else if(!strncmp(car, "Return", 6)) {
	*val = '\n';
    } else if(!strncmp(car, "Control", 7)) {
	// Controle
	*val = 0;
    } else if(!strncmp(car, "ugrave", 6)) {
	*val = 'ù';
    } else if(!strncmp(car, "twosuperior", 11)) {
	// XXX je c pas
	*val = 0;
    } else if(!strncmp(car, "Shift", 5)) {
	// Majuscule
	*val = 0;
    } else if(!strncmp(car, "asterisk", 8)) {
	*val = '*';
    } else if(!strncmp(car, "comma", 5)) {
	*val = ',';
    } else if(!strncmp(car, "semicolon", 9)) {
	*val = ';';
    } else if(!strncmp(car, "colon", 5)) {
	*val = ':';
    } else if(!strncmp(car, "exclam", 6)) {
	*val = '!';
    } else if(!strncmp(car, "Shift", 5)) {
	*val = 0;
    } else if(!strncmp(car, "Alt", 3)) {
	*val = 0;
    } else if(!strncmp(car, "space", 5)) {
	*val = ' ';
    } else if(!strncmp(car, "Caps_Lock", 9)) {
	*val = 0;
    } else if(!strncmp(car, "less", 4)) {
	*val = '<';
    } else if(!strncmp(car, "one", 3)) {
	*val = '1';
    } else if(!strncmp(car, "two", 3)) {
	*val = '2';
    } else if(!strncmp(car, "three", 5)) {
	*val = '3';
    } else if(!strncmp(car, "four", 4)) {
	*val = '4';
    } else if(!strncmp(car, "five", 4)) {
	*val = '5';
    } else if(!strncmp(car, "six", 3)) {
	*val = '6';
    } else if(!strncmp(car, "seven", 5)) {
	*val = '7';
    } else if(!strncmp(car, "eight", 5)) {
	*val = '8';
    } else if(!strncmp(car, "nine", 4)) {
	*val = '9';
    } else if(!strncmp(car, "zero", 4)) {
	*val = '0';
    } else if(!strncmp(car, "degree", 6)) {
	*val = '°';
    } else if(!strncmp(car, "plus", 4)) {
	*val = '+';
    } else if(!strncmp(car, "sterling", 8)) {
	*val = '£';
    } else if(!strncmp(car, "percent", 7)) {
	*val = '%';
    } else if(!strncmp(car, "mu", 2)) {
	*val = 'µ';
    } else if(!strncmp(car, "question", 8)) {
	*val = '?';
    } else if(!strncmp(car, "period", 6)) {
	*val = '.';
    } else if(!strncmp(car, "slash", 5)) {
	*val = '/';
    } else if(!strncmp(car, "section", 7)) {
	*val = '§';
    } else if(!strncmp(car, "greater", 7)) {
	*val = '>';
    } else if(!strncmp(car, "numbersign", 10)) {
	*val = '#';
    } else if(!strncmp(car, "braceleft", 9)) {
	*val = '{';
    } else if(!strncmp(car, "bracketleft", 11)) {
	*val = '[';
    } else if(!strncmp(car, "bar", 3)) {
	*val = '|';
    } else if(!strncmp(car, "backslash", 9)) {
	*val = '\\';
    } else if(!strncmp(car, "at", 2)) {
	*val = '@';
    } else if(!strncmp(car, "bracketright", 12)) {
	*val = ']';
    } else if(!strncmp(car, "braceright", 10)) {
        *val = '}';
    } else if(!strncmp(car, "currency", 8)) {
	*val = '¤';
    } else {
	printf("%s inconnu\n", car);
    }
}


int parse_line(char * ligne, char * min, char * maj, char * altg) {
    char code[5] = "";
    char mn[18] = "";
    char mj[18] = "";
    char ag[18] = "";
    int i = 0;
    int keycode = 0;
    int len = strlen(ligne);
/*    for(i = 0; i < 17; i++) {
        mn[i] = 0;
	mj[i] = 0;
	ag[i] = 0;
    }
    i = 0;*/
    if(!strncmp(ligne, "keycode", 7)) {
        memcopy(code, ligne+8, 3);
	code[4] = 0;
	pre_atoi(code);
	keycode = atoi(code);
	if(len > 49) {
	    memcopy(ag, ligne + 48, 17);
	    ag[17] = 0;
	}
	if(len > 31) {
	    memcopy(mj, ligne + 31, 17);
	    mj[17] = 0;
	}
	if(len > 14) {
	    memcopy(mn, ligne + 14, 17);
	    mn[17] = 0;
	}

	i = 0;
	while(mn[i] != 0 && mn[i] != ' ' && mn[i] != '\n') {
	   i++;
	}
	mn[i] = 0;

	i = 0;
	while(mj[i] != 0 && mj[i] != ' ' && mj[i] != '\n') {
	   i++;
	}
	mj[i] = 0;

	i = 0;
	while(ag[i] != 0 && ag[i] != ' ' && ag[i] != '\n') {
	   i++;
	}
	ag[i] = 0;

	if(strlen(mn) == 1) {
	    min[keycode] = mn[0];
	} else {
            conv_nom_to_ascii(mn, &(min[keycode]));
	}
	if(strlen(mj) == 1) {
	    maj[keycode] = mj[0];
	} else {
            conv_nom_to_ascii(mj, &(maj[keycode]));
	}
	if(strlen(ag) == 1) {
	    altg[keycode] = ag[0];
	} else {
            conv_nom_to_ascii(ag, &(altg[keycode]));
	}

	return keycode + 1;
    } else if(!strncmp(ligne, "EOF", 3)) {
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
        while(lu != '\n') {
            read(f, &lu, 1);
	    ligne[j++] = lu;
	}
/*	for(k = j+1; k<70; k++) {
            ligne[k] = '\0';
	}*/
        i++;
    } while (parse_line(ligne, min, maj, altg));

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
    write(1, "Choix du clavier\n", 17);
    write(1, "1. fr-latin1\n", 13);
    write(1, "2. us-latin1\n", 13);
    read(0, &choix, 1);
    switch(choix) {
    case '1':
	parse_file("/floppy/latin1.fr", min, maj, altg);
	break;
    case '2':
	parse_file("/floppy/latin1.us", min, maj, altg);
	break;
    default:
	printf("Choix incorrect\n");
	return -2;
    }
    keymap(min,maj,altg);
}
