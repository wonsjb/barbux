#include<io.h>
#include<process.h>
#include <stdio.h>
#include <barbux.h>
#include <console.h>
#include <string.h>
int __debug=0;

void clavier();

static int ctrl,alt,shift;

static char min[128]=
    {   /*0-19*/  0,'²','&','é','\"','\'','(','-','è','_','ç','à',')','=',127,0,'a','z','e','r',
	/*20-39*/ 't','y','u','i','o','p','^','$','\n',0,'q','s','d','f','g','h','j','k','l','m',
	/*40-59*/ 'ù','*',0,'<','w','x','c','v','b','n',',',';',':','!',0,0,0,' ',0,0,
	/*60-79*/ 0,0,0,0,0,0,0,0,0,0,'-','7','8','9','+','4','5','6',0,'1',
	/*80-99*/ '2','3','0','.',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*100-119*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*120-127*/ 0,0,0,0,0,0,0,0 };

static char maj[128]=
    {   /*0-19*/  0,0,'~','1','2','3','4','5','6','7','8','9','0','°','+',0,'A','Z','E','R',
	/*20-39*/ 'T','Y','U','I','O','P',0,'£','\n',0,'Q','S','D','F','G','H','J','K','L','M',
	/*40-59*/ '%','µ',0,'>','W','X','C','V','B','N','?','.','/','§',0,0,0,' ',0,0,
	/*60-79*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*80-99*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*100-119*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*120-127*/ 0,0,0,0,0,0,0,0 };

static char altg[128]=
    {   /*0-19*/  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*20-39*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*40-59*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*60-79*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*80-99*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*100-119*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	/*120-127*/ 0,0,0,0,0,0,0,0 };

void init_clavier()
{
    add_idt(0x21,&clavier);
    outb(inb_p(0x21)&~0x02,0x21);
    ctrl = 0;
    alt = 0;
    shift = 0;
    printk("Clavier initialise\n");
}

static char scan_to_ascii(char a)
{
    unsigned char ua = (unsigned char) a;
    int make = !(((ua & 0x80)>>7)==1);
    ua&=0x7f;
   
//    printk(" scan_to_ascii %d ",a);
    if(!shift && !ctrl && !alt && make)
    {
	return(min[ua]);
    }
    if(shift && !ctrl && !alt && make)
    {
	return(maj[ua]);
    }
    if(!shift && !ctrl && alt && make)
    {
	return(altg[ua]);
    }
    return -1;

}

int special(char a)
{
    unsigned char ua = (unsigned char) a;
    int make = !(((ua & 0x80)>>7)==1);
    ua&=0x7f;
    
    if(ua >=59 && ua <=68)
    {
	if(!make) return 1;
	set_current_console((int)ua-59);
	return 1;
    }

    if(ctrl && alt && min[(int)a]=='0') __debug=0;
    if(ctrl && alt && min[(int)a]=='1') __debug=1;

    switch (ua)
    {
	case 29:
	    ctrl = make;
	    break;
	case 42:
	    if(shift == 0) {
	        shift = make;
	    } else {
		shift = 0;
	    }
	    break;
	case 56:
	    alt = make;
	    break;
	default:
	    return 0;
    }
    return 1;
}
    
//static struct process * asker = NULL;

void wait_for_clavier(struct process * ask)
{
    set_pending(ask->console,ask);
}
void do_clavier()
{
    char a,ascii;
    int i ;

    unsigned long cr3 = get_current_cr3();

    get_system_cr3();
//    printk("clavier\n");
    i = get_current_console();
    a=inb(0x60);
    if(!special(a))
    {
	ascii = scan_to_ascii(a);
	if(ascii!=-1)
	{
	    putchar_clavier(ascii,i);
//	    if(putchar_clavier(ascii,i)==-1)
//		printk("buffer de %d plein\n",i);
/*	    if (is_pending(i))
	    {
		struct process * pend=get_pending(i);
		set_pending(i,NULL);
		pend->state=SYSTEM;
	    }
  */  
	}
    }

//    printk("fin clavier\n");
    get_cr3(cr3);

    outb(0x20,0x20);
}

int load_keymap(char * _min, char * _maj, char * _altg) {
    char min_tmp[128];
    char maj_tmp[128];
    char altg_tmp[128];
    
    get_user_cr3();
    memcpy(min_tmp, _min, 128);
    memcpy(maj_tmp, _maj, 128);
    memcpy(altg_tmp, _altg, 128);
    get_system_cr3();
    memcpy(min, min_tmp, 128);
    memcpy(maj, maj_tmp, 128);
    memcpy(altg, altg_tmp, 128);
   
    printk("%c",min[20]);
    printk("%c",maj[20]);

    ctrl = 0;
    shift = 0;
    alt = 0;
    
    return 0;
}
