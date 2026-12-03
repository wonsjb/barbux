/* $Id: video.c,v 1.3 2006/10/08 22:22:50 rmp91 Exp $ */

#include <io.h>
#include <stdio.h>
#include <mem.h>
#define VIDEO ((char*) 0xb8000)

char * video = VIDEO;

void init_video()
{
    outb(0x0a,0x3d4);
    outb(0,0x3d5);
    
    outb(0x0b,0x3d4);
    outb(13,0x3d5);
}

void clear(void)
{
    int i;
    char * video=VIDEO;
    for(i=0;i<2000;i++)
    {
	video[i+i]=' ';
	video[i+i+1]=0x07;
    }
}

void copy2video(char * buffer,char * couleur)
{
    int i;
    char * video=VIDEO;
    if (couleur == NULL)
	for(i=0;i<2000;i++)
	{
	    video[i+i]=buffer[i];
	}
    else
	for(i=0;i<2000;i++)
	{
	    video[i+i]=buffer[i];
	    video[1+i+i]=couleur[i];
	}
}

void printxy(char c,int x,int y,char color)
{
    char * video=VIDEO;
    int i;
    i=y*80+x;
    i*=2;
    video[i]=c;
    video[i+1]=color;
}

void cursorxy(int x,int y)
{
    short s;
    char a;
    s=(short) ((x-1)+(y-1)*80);
    outb(0x0e,0x3d4);
    a=(char)(s>>8) & 0xff;
    outb(a,0x3d5);
    outb(0x0f,0x3d4);
    a=(char)((s) & 0xff);
    outb(a,0x3d5);
}

static char *early_vidmem;
static int early_col;

void early_console_init(void)
{
	clear();
	early_vidmem = (char *) VIDEO;
	early_col = 0;
}

void early_print (const char *str)
{
	while (*str) {
		if (*str == '\n')
		{
			while (early_col < 80)
			{
				*early_vidmem++ = ' ';
				*early_vidmem++ = 0x07;
				early_col++;
			}
			early_col = 0;
			str++;
		}
		else 
		{
			*early_vidmem++ = *str++;
			*early_vidmem++ = 0x07;
			early_col++;
			if (early_col == 80)
				early_col = 0;
		}
	}
}


