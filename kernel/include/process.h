/* $Id: process.h,v 1.9 2006/11/11 16:50:43 rmp91 Exp $ */


#ifndef PROCESS_H
#define PROCESS_H

#ifndef __ASSEMBLY__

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

/* Saved process context. Only need %esp on i386, the rest is pushed on the stack */
struct process_context
{
    unsigned long esp;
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
    struct process_context context;
    vaddr_t stack;  /* Points on the top of the stack */
    int kernel;     /* Kernel thread? */
    int pid;
    int uid;
    int priority;
    struct process * prev;
    struct process * suiv;
    int state;
    long ttl;
    unsigned long tts;
    unsigned long utime, stime;
    int timeout;
    int console;
    void * meminfo;
    struct fichier ** fichier;
    int semaphore;
    void (*vengence)(void);
    struct process * parent;
    int signal_parent;
    struct procmem implant;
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

extern int pilesys[];
extern struct tss tss_systeme[] ;
extern struct process _init;
extern struct process * current;
extern struct process * proc0;
extern volatile unsigned long jiffies;
extern int scheduling;

void wake(int pid);
void wake_up(struct process * p);
void wake_up_value(struct process * p,void * value);
int go_to_sleep(int timeout);
int go_to_sleep_value(int timeout, void ** p_value);
void uninterruptible_sleep(int timeout);
void udelay(unsigned long usecs);

void init_scheduling(void);
void proc0_init(void);
void reaper_init(void);
int kernel_thread(void(*func)(void));
int fork_exec(const char * name, int console, int block);
struct process * create_process(int kernel);
void process_exit(struct process *p);
void init_hardware_context(struct process *p, vaddr_t code_addr, vaddr_t stack_addr);

struct process * get_process(int pid);

#endif  /* __ASSEMBLY__ */

/* Process kernel stack size */
#define KSTACK_SZ   0x4000  /* 4 pages (16k) */

/* Process state */
#define RUNNING 0
#define STOPPED 1
#define SLEEPING 2
#define UNINTERRUPTIBLE 3
#define MORT 4

/* Saved hardware context access */
#define PROC_CTX_ESP    0
/* Stack vaddr offset in process struct */
#define PROC_STACK      4
/* ESP0 offset in a TSS */
#define TSS_ESP0        4

#endif
