#include "console.h"

int main()
{
    char choix;
    char min[128];
    char maj[128];
    char altg[128];
    char inutile;
    int f,i;
    write(1, "Choix du clavier\n", 17);
    write(1, "1. AZERTY\n", 10);
    write(1, "2. QWERTY\n", 10);
    read(0, &choix, 1);
    switch(choix) {
    case '1':
        if((f = open("/floppy/azerty",1)) == 0) {
	    return -1;
	} else {
	    for(i=0;i<127;i++) {
 	        read(f, min+i,1);
	    }
	    read(f, &inutile,1);
	    read(f, maj,128);
	    read(f, &inutile,1);
	    read(f, altg,128);
	    read(f, &inutile,1);
	    
	    close(f);
	}
	printf("AZERTY\n");
	break;
    case '2':
        if((f = open("/floppy/qwerty",1)) == 0) {
	    return -1;
	} else {
	    read(f, min,128);
	    read(f, &inutile,1);
	    read(f, maj,128);
	    read(f, &inutile,1);
	    read(f, altg,128);
	    read(f, &inutile,1);
	    close(f);
	}
	printf("QWERTY\n");
	break;
    default:
	printf("Choix incorrect\n");
	return -2;
    }
    	
    keymap(min,maj,altg);
}
