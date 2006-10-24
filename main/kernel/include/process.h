/* $Id: process.h,v 1.5 2006/10/24 17:57:34 barbux Exp $ */


#ifndef PROCESS_H
#define PROCESS_H

#include<sched.h>
#include<fichier.h>
#include<mutex.h>
#include<memzone.h>
#include<file.h>
#include<btypes.h>

struct semaphore
{
    int mutex;
    int sid;
};

struct tss
{
    int ret;
    int esp0;
    short ss0;
    short dummy0;
    int esp1;
    short ss1;
    short dummy1;
    int esp2;
    short ss2;
    short dummy2;
    int reserved;
    int eip;
    int eflags;
    int eax;
    int ecx;
    int edx;
    int ebx;
    int esp;
    int ebp;
    int esi;
    int edi;
    short es;
    short dummy4;
    short cs;
    short dummy5;
    short ss;
    short dummy6;
    short ds;
    short dummy7;
    short fs;
    short dummy8;
    short gs;
    short dummy9;
    short gdt;
    short dummy10;
    short T;
    short carteES;
};




struct TSS
{
    short limite;
    short base1;
    char base2;
    unsigned p:1;
    unsigned dpl:2;
    unsigned dt:1;
    unsigned type:4;
    unsigned g:1;
    unsigned zero:2;
    unsigned avl:1;
    unsigned limite2:4;
    char base3;
};

struct process_context
{
    int ebx;
    int ecx;
    int edx;
    int edi;
    int esi;
    int cr3;
    int eax;
    int ebp;
    int gs;
    int fs;
    int es;
    int ds;
    int eip;
    int cs;
    int eflags;
    int esp;
    int ss;
};

struct procmem
{
    void * code;
    void * constdata;
    void * env;
    void * pile;
    void * data;
};

                          

struct process
{
    int systeme;
    int kernel;
    int pid;
    int uid;
    int priority;
    struct process_context * context;
    struct process_context * system_context;
    struct process * prev;
    struct process * suiv;
    int state;
    unsigned long time;
    long ttl;
    unsigned long tts;
    int console;
    void * meminfo;
    struct fichier ** fichier;
    int semaphore;
    void (*vengence)(void);
    struct process * parent;
    int signal_parent;
    struct procmem implant;
    void * pilesys;
    void * pilesave;
    int nb_fils;
    struct process * fils_waiting;
    int wait_fils;
    mutex_t mutex_wait;
    mutex_t mutex_wait2;
    mutex_t mutex_wait3;
    int ret_val;
    int wait_for_wait;
    void * value;
    struct Space * space;
    file fifo;
	err_t _errno;
	char * error_desc;
};


struct procinfo
{
  int pid;
  int uid;
  int priority;
  int time;
  int console;
  int state;
};

#define RUNNING 0
#define STOPPED 1
#define SLEEPING 2
#define MORT 4
#define SYSTEM_SLEEP 5
#define SYSTEM_WAKE 6
#define SYSTEM_TIMEOUT 7
#define UNINTERRUPTIBLE 8

extern int pilesys[];
extern struct tss tss_systeme[] ;
extern struct process _init;
extern struct process * current;
extern struct process * init;
extern volatile unsigned long jiffies;
extern int scheduling;

void wake(int pid);
void wake_up(struct process * p);
void wake_up_value(struct process * p,void * value);
void get_system_cr3();

void udelay(unsigned long usecs);
void k_msleep(int msec);

void get_user_cr3();

void get_cr3(unsigned long cr3);
unsigned long get_current_cr3();
int go_to_sleep(int timeout);
int go_to_sleep_value(int timeout, void ** p_value);

void init_scheduling();
void init_scheduling2();
int kernel_thread(void(*func)(void));
int user_process(void * prog , int taille,int console);

void affiche_process(struct process_context *p);

int free_process(struct process * p);
void process_exit();
struct process * create_process(int kernel);
int delete_process(int i);
void create_init();
#endif
