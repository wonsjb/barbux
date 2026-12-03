/* $Id: barbux.h,v 1.3 2006/11/11 16:50:43 rmp91 Exp $ */


#ifndef BARBUX_H
#define BARBUX_H

// Definition des fonction externes des modules

// console.c
int get_current_console();
struct process * get_pending(int console);
int putchar(int i,char ch);
char getchar_clavier(int i);
int set_pending(int i,struct process * pend);
int is_pending(int i);
int get_owner(int i);
int set_owner(int i,int pid);
int get_current_console();
void set_current_console(int i);
void init_console();
int add_console();
int del_console(int i);
int clear_console(int i);
int text(int i,char* a);
int printk(const char *fmt, ...);


#endif
