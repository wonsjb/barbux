/* $Id: io.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

/*
void out(unsigned short port,char c)
{
    __asm__("mov %0,%%al;" "mov %1,%%dx;" "out %%al,%%dx" : "=m" (c) , "=m" (port) );
}

char in(unsigned short port)
{
    char c;
    __asm__("mov %0,%%dx;" "in %%dx,%%al;" "mov %%al,%1": "=m" (port),"=m" (c));
    return c;
}

void cli()
{
    __asm__("cli");
}

void sti()
{
    __asm__("sti");
}
*/	
