/* $Id: process.c,v 1.7 2006/09/17 22:36:57 barbux Exp $ */

#include <io.h>
#include <process.h>
#include <memprocess.h>
#include <stdio.h>
#include <process.h>
#include <kalloc.h>
#include <file.h>
#include <string.h>
#include <console.h>
#include <memzone.h>

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern int _pilesys[];
extern int  pilesys[];
extern int piletss[];
extern int piletss_end[];

extern char user_text_addr[];
extern char user_data_addr[];
extern char user_const_data_addr[];
extern char user_stack_addr[];
extern char user_env_addr[];

int self_sleep;
int scheduling;

extern struct tss tss_systeme[] ;

struct process _init;
struct process_context _init_context;

volatile unsigned long jiffies=0;
struct process * current;
struct process * init;
void relatch();

int reschedule = 0;
int resystem = 0;

inline void get_system_cr3()
{
    __asm__("movl $barbux_pg_dir_addr,%%eax ;" " movl %%eax,%%cr3":);
}

inline void get_user_cr3()
{
    __asm__("movl %0,%%eax ;" "movl %%eax,%%cr3" : "=m" (current->context->cr3));
}

inline void get_cr3(unsigned long cr3)
{
    __asm__("movl %0,%%eax ;" "movl %%eax,%%cr3" : "=m" (cr3));
}

unsigned long get_current_cr3()
{
    unsigned long cr3;
    __asm__("movl %%cr3,%%eax ;" "movl %%eax,%0" : "=m" (cr3));
    return cr3;
}

void affiche_process(struct process_context *p)
{
    printk("eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n",p->eax,p->ebx,p->ecx,p->edx);
    printk("esi 0x%x edi 0x%x esp 0x%x eip 0x%x\n",p->esi,p->edi,p->esp,p->eip);
    printk("ebp 0x%x cr3 0x%x cs 0x%x ss 0x%x\n",p->ebp,p->cr3,p->cs,p->ss);
    printk("ds 0x%x es 0x%x fs 0x%x gs 0x%x\n",p->ds,p->es,p->fs,p->gs);
    printk ("cr3 0x%x\n", p->cr3);
}


int get_free_kernel_process(struct process **av)
{
    struct process * p = init;
    int i=1;
    p=p->suiv;
    while(1)
    {
        if(i!=p->pid)
        {
            *av=p;
            return i;
        }
        i++;
        if ((p->pid)==100) return -1;   // plus de place pour un process kernel
        p=p->suiv;
    }
    return -1;
}

int get_free_user_process(struct process **av)
{
    struct process * p = init;
    int i=100;
    p=p->suiv;
    while(p->pid<100 && p->pid!=0) p=p->suiv;
    while(1)
    {
        if(i!=p->pid)
        {
            *av=p;
            return i;
        }
        i++;
        p=p->suiv;
    }
}

struct process * get_process(int i)
{
    struct process * p = init;
    p=p->suiv;
    while(p!=init)
    {
        if (p->pid==i) return p;
        p=p->suiv;
    }
    return NULL;
}

struct process * create_process(int kernel)
{
    int i;
    struct process * tmp;
    struct process * av;
    if (kernel==1) i=get_free_kernel_process(&av);
    else i=get_free_user_process(&av);
    if(i==-1) return NULL;
    tmp = (struct process *)kalloc(sizeof(struct process));
    //    printk("j'ai demande %d et j'ai recu %x\n",sizeof(struct process),tmp);
    memcpy((char*)tmp,(char*)current,sizeof(struct process));
    tmp->pid=i;
    tmp->time=0;
    tmp->context=(struct process_context *)kalloc(sizeof(struct process_context));
    //    printk("j'ai demande %d et j'ai recu %x\n",sizeof(struct process_context),tmp->context);
    memcpy((char*)tmp->context,(char*)current->context,sizeof(struct process_context));
    tmp->suiv=av;
    tmp->prev=av->prev;
    av->prev=tmp;
    tmp->prev->suiv=tmp;
    tmp->systeme=kernel;
    tmp->kernel=kernel;
    tmp->fifo=NULL;
    tmp->error_desc=NULL;
    //    printk("creation de %d %x %x %x\n",i,tmp->prev,tmp,tmp->suiv);
    return tmp;
}

void process_exit()
{
    free_process(current);
    current = NULL;
    reschedule=1;
    __asm__("int $0x68");
}

static file file_process;

int do_delete_process(struct process * p);

void process_garbage()
{
    struct process * tmp;
    file_process = creer_file(ONE_READ,0);

    while(1)
    {
        tmp = get_process((int)file_read(file_process));
        do_delete_process(tmp);
    }

}

int delete_process(int i)
{
    //file_write(file_process,(void*) i);
    struct process * tmp;
    tmp = get_process(i);
    do_delete_process(tmp);

    return 0;
}

int do_delete_process(struct process * tmp)
{
    struct process * prev, *suiv;
    int state;
    prev = tmp->prev;
    suiv = tmp->suiv;
    if(tmp!=current) tmp->state = STOPPED;
    if(tmp->signal_parent)
        tmp->parent->state=RUNNING;
    if(tmp->kernel == 0)
    {
        detruire_fichier(tmp);
        free_mem_process(mm_get_cr3(tmp->space), (unsigned int)tmp->meminfo);
        mm_delete_space(tmp->space);
    }

    if(tmp->fifo!=NULL) file_remove(tmp->fifo,tmp);
    if (tmp->pilesave!=NULL) kfree(tmp->pilesave);
    if (tmp->error_desc!=NULL) kfree(tmp->error_desc);

    if(tmp != current)
    {
        state = current->state;
    }
    current->state = UNINTERRUPTIBLE;

    kfree(tmp->context);
    if(tmp == current) current = PROCESS_EXITING;
    kfree(tmp);

    prev->suiv=suiv;
    suiv->prev=prev;

    if(current !=PROCESS_EXITING) current->state=state;
    return 0;
}

int free_process(struct process * p)
{
    do_delete_process(p);
    return 0;
}
extern int __debug;
void schedule(struct process_context * current_context)
{
    struct process * p;
    if(current!=NULL)
    {
        current->time++;
        current->ttl--;
    }


    // current can be null if the current process just exited
    if (current == NULL || current->ttl<=0)
    {
        if(current!=NULL)
        {
            p=current->suiv;
        }
        else
        {
            p=init;
        }

        while(p->state!=RUNNING && p->state !=SYSTEM && p->state!=SYSTEM_WAKE)
        {
            if(p->state==SLEEPING)
            {
                if (p->tts <= jiffies)
                {
                    p->state=RUNNING;
                    p->tts = 0; // pour signaler au process dormant son timeout
                    break;
                }
            }

            // This code is probably obsolete ...
            if(p->state == MORT)
            {
                struct process * p2=p->suiv;
                delete_process(p->pid);
                p=p2;
                continue;
            }

            if(p->state == SYSTEM_SLEEP && p->tts!=0 && p->tts<=jiffies)
            {
                p->state = SYSTEM_TIMEOUT;
                p->tts = 0;
                break;
            }

            p=p->suiv;
        }

        if (p->state==SYSTEM)
        {
            p->state = RUNNING;
            resystem = 1;
        }

        p->ttl=p->priority;

        // have we actually changed ?
        if (current != p || current == init)
        {
            if(current!=NULL) memcpy((char*)current->context,(char*)current_context,sizeof(struct process_context));
            memcpy((char*)current_context,(char*)p->context,sizeof(struct process_context));
            current=p;
        }

        //if(p->pid==101)    affiche_process(p->context);
        //    if(current->pid != p->pid && (current->pid == 1 || p->pid == 1))
        //        if(current->pid!=0) printk("Switch !!! %d -> %d time = %d jiffies = %d\n",current->pid,p->pid,current->time,jiffies);
    }
}

void do_switch_task(struct process_context current_context)
{
    //    if(__debug == 1) text(0,"+");
    if (current == NULL) goto suite;//{printk("process null\n"); goto suite;}
    if (current == PROCESS_EXITING) goto fin;
    //  if(__debug == 1) printk("process %x %d %d %d\n",current,current->pid,current->state, UNINTERRUPTIBLE);
    if (current->state==UNINTERRUPTIBLE) goto fin;  // process systeme non interruptible
    //    if(__debug == 1) text(0,"1");
    if (current_context.cs == 0x10 && !current->kernel && current->state!=SYSTEM_SLEEP) goto fin; // en appel systeme
    //    if(__debug == 1) text(0,"2");
    if (current->kernel && current->state==STOPPED && self_sleep == 0) goto fin; // un process systeme va bientot se coucher, on le laisse faire
    //    if(__debug == 1) text(0,"3");
    if (!current->kernel && current->state==SYSTEM_SLEEP && self_sleep == 0) goto fin; // un process user va bientot se coucher, on le laisse faire
    //    if(__debug == 1) text(0,"4");

suite:

    scheduling=1;
    schedule(&current_context);
    scheduling=0;

    //    printk("%x %x \n",inb_p(0x21),inb_p(0xa1));

fin:

    outb_p(0x20,0x20);

    /* if(jiffies == 200)
       {
       __asm__("cli");
       while(1);
       }*/


    /*    get_console_xy(0,&x,&y);
          set_console_xy(0,40,10);
          printk("jiffies %d",jiffies);
          set_console_xy(0,x,y);*/
    //    __asm__("sti");
}

void switch_task();
void switch_task_2();

void testtimer();

static void init_timer()
{
    outb_p(0x36,0x43);
    outb_p(LATCH & 0xff,0x40);
    outb(LATCH >> 8,0x40);
}

static void init_tss()
{

    tss_systeme->esp0= ((int)piletss_end) - 5 * sizeof(int);
    tss_systeme->ss0=0x18;
    //    printk("((int)&piletss[0]) : %x\n",((int)&piletss[0]));
    __asm__("movw $0x30,%ax ; ltr %ax;");

}

void create_init()
{
    init=&_init;
    init->context=&_init_context;
    current=init;
    init->kernel =1;
    init->uid=0;
    init->pid=0;
    init->priority=1;
    init->time=0;
    init->ttl=1;
    init->systeme=1;
    init->semaphore=0;
    init->state=RUNNING;
    init->prev=init;
    init->suiv=init;
    init->fichier = NULL;
    init->wait_fils=0;
    init->wait_for_wait=0;
    init->nb_fils=0;
    init->fils_waiting=NULL;
    mutex_init(&(init->mutex_wait),UNLOCKED);
    mutex_init(&(init->mutex_wait2),LOCKED);
    mutex_init(&(init->mutex_wait3),LOCKED);

}

int kernel_thread(void(*func)(void))
{
    struct process * p;
    cli();
    //    outb(inb_p(0x21)|0x01,0x21); // pas de timer pendant un kernel_thread
    //    printk("entre dans create_process");
    p=create_process(1);

    void * thread_stack_beg = kalloc(0x4000);
    // We let place on the stack to have the saved esp/ss/eflags/eip/cs
    int thread_stack_end = (int)thread_stack_beg + 0x3FEC;

    //    printk("process %d : %x\n",p->pid,p);
    p->context->eip=(int)func;
    p->context->esp=(int)thread_stack_end;
    p->context->ebp=(int)thread_stack_end;
    p->context->ss=0x18;
    p->context->ds=0x18;
    p->context->es=0x18;
    p->context->fs=0x18;
    p->context->gs=0x18;
    p->context->cs=0x10;

    p->pilesave=NULL;
    p->parent = current;
    p->signal_parent = 0;

    p->semaphore = 0;
    p->priority=50;
    p->fichier = NULL;
    //    printk("creation de process: pile=%x\n",p->context->esp);
    //    printk("sortie de create_process\n");
    p->wait_fils=0;
    p->wait_for_wait=0;
    p->nb_fils=0;
    p->fils_waiting=NULL;
    mutex_init(&(p->mutex_wait),UNLOCKED);
    mutex_init(&(p->mutex_wait2),LOCKED);
    mutex_init(&(p->mutex_wait3),LOCKED);

    current->nb_fils++;

    //    outb(inb_p(0x21)&~0x01,0x21); // c bon, on peut autoriser le timer
    printk("Process nb %d is alive...\n",p->pid,p);
    sti();
    return p->pid;
}

int do_debug_stack=0;

int user_process(void * prog , int taille,int console)
{
    struct process * p;
    struct MemProc m;
    int i;

    //    outb(inb_p(0x21)|0x01,0x21); // pas de timer pendant un kernel_thread
    //    printk("creation d'un programme de taille %d\n",taille);

    cli();
    p=create_process(0);

    p->state=STOPPED;

    int pid = p->pid;

    m.In.NumProcess=pid;
    m.In.NbCodePage=10;
    m.In.CodeEntry=(void*) user_text_addr;
    m.In.NbDataPages=0;
    m.In.DataEntry=(void*) user_data_addr;
    m.In.NbStackPages=10;
    m.In.StackEntry=(void*) user_stack_addr;

    //printk("ici ...\n");
    create_mem_process(&m,p);
    //printk("et la ...\n");

    memcpy(m.Out.CodeEntry,prog,taille);

    p->implant.code=(void*) user_text_addr;
    p->implant.data=(void*) user_data_addr;
    p->implant.constdata=(void*) user_const_data_addr;
    p->implant.pile=(void*) user_stack_addr;
    p->implant.env=(void*) user_env_addr;

    p->pilesave=NULL;
    p->system_context=NULL;

    //   printk("process %d : %x\n",p->pid,p);
    p->context->cs=0x23;
    p->context->ss=0x2b;
    p->context->es=0x2b;
    p->context->fs=0x2b;
    p->context->ds=0x2b;
    p->context->gs=0x2b;
    p->context->cr3=m.Out.cr3;
    //   printk("Valeur du cr3 : %x \n",m.Out.cr3);
    p->context->eip=(unsigned int) user_text_addr;
    p->context->esp=(unsigned int) user_stack_addr + 0x9fec;
    p->semaphore = 0;
    p->parent = current;
    p->signal_parent = 0;

    p->console = console;

    create_fichier(p);
    p->priority=5;
    i=kernel_clean(&m);

    p->state=RUNNING;

    p->wait_fils=0;
    p->wait_for_wait=0;
    p->nb_fils=0;
    p->fils_waiting=NULL;
    mutex_init(&(p->mutex_wait),UNLOCKED);
    mutex_init(&(p->mutex_wait2),LOCKED);
    mutex_init(&(p->mutex_wait3),LOCKED);

    current->nb_fils++;

    printk("pid:%d %d\n",pid,pid);
    //    outb(inb_p(0x21)&~0x01,0x21); // c bon, on peut autoriser le timeri
    do_debug_stack=1;
    int popo = pid;
    sti();
    printk("ceci est un message %x %d %d %d \n",&popo,pid,popo,pid);

    return pid;
}

int go_to_sleep_value(int timeout, void ** p_value)
{
    int i;
    i=go_to_sleep(timeout);
    *p_value = current->value;
    return i;
}

int go_to_sleep(int timeout)
{
    static int i;

    //if(timeout) printk("go_to_sleep : current->kernel %d , timeout %d \n",current->kernel,timeout);

    if(current->kernel==1)
    {
        if(timeout == 0)
        {
            current->state = STOPPED;
            current->ttl = 0;
            __asm__("sti;int $0x68");
            return 0;
        } else
        {
            current->state = SLEEPING;
            current->ttl = 0;
            current->tts = jiffies + (unsigned long) timeout;
            __asm__("sti;int $0x68");
            return((current->tts == 0)?-1:0);
        }
    }

    //    printk("hum, je vais bientot aller me coucher %x %d, %d\n",current ,current->pid, current->state);

    if(current->pilesave==NULL)
    {
        //    printk("allocation de current->pilesave\n");
        current->pilesave=kalloc(4096*sizeof(int));
    }
    memcpy(current->pilesave,piletss,4096*sizeof(int));
    if(current->system_context==NULL)
    {
        //    printk("allocation de current->system_context\n");
        current->system_context=kalloc(sizeof(struct process_context));
    }
    memcpy(current->system_context, current->context ,sizeof(struct process_context));

    current->systeme = 1;
    current->state = SYSTEM_SLEEP;
    current->ttl = 0;
    if (timeout) current->tts = jiffies + (unsigned long)timeout;
    else current->tts = 0;

    //    printk("bientot dodo !!\n");

    __asm__("sti;int $0x68");  // c'est ici que le process s'endors

    if (current->state==SYSTEM_TIMEOUT)
    {
        current->state = UNINTERRUPTIBLE;
        for(i=0;i<4096;i++)
        {
            ((int *)piletss)[i]=((int*)current->pilesave)[i];
        }


        memcpy(current->context, current->system_context, sizeof(struct process_context));
        current->systeme = 0;

        current->state = RUNNING;
        //     printk("finit dodo , timeout ...\n");

        return -1;
    } else
    {
        current->state = UNINTERRUPTIBLE;
        for(i=0;i<4096;i++)
        {
            ((int *)piletss)[i]=((int*)current->pilesave)[i];
        }
        memcpy(current->context, current->system_context, sizeof(struct process_context));
        current->systeme = 0;
        current->state = RUNNING;
        //      printk("finit dodo !!\n");
        return 0;
    }

}

void init_scheduling()
{
    init_tss();
    create_init();
    //    create_process();
    //    create_process();
    __asm__("cli");
    init_timer();


    add_idt(0x20,&switch_task);
    add_idt(0x68,&switch_task_2);
    outb(inb_p(0x21)&~0x01,0x21);
    //   __asm__("sti");
}

void relatch()
{
    outb_p(0x36,0x43);
    outb_p(LATCH & 0xff,0x40);
    outb(LATCH >> 8,0x40);
    __asm__("sti");
}

void interruptible_sleep_on(struct process * p)
{
    p->state = STOPPED;
}

void wake_up(struct process * p)
{
    //    text(0," wake_up !!!\n");
    if(p->state == SYSTEM_SLEEP) p->state = SYSTEM_WAKE;
    else p->state = RUNNING;
}

void wake_up_value(struct process * p,void * value)
{
    p->value = value;
    if(p->state == SYSTEM_SLEEP) p->state = SYSTEM_WAKE;
    else p->state = RUNNING;
}

void wake(int pid)
{
    struct process * p;
    p=get_process(pid);
    if(p->state == SYSTEM_SLEEP) p->state = SYSTEM_WAKE;
    else p->state = RUNNING;
}

void add_timer(long jiffies, void (*fn)(void)){};

void sleep_on(struct process **p)
{
    struct process *tmp;

    if (!p)
        return;
    if (current == init)
        panic("task[0] trying to sleep");
    tmp = *p;
    *p = current;
    current->state = STOPPED;
    //    schedule();
    if (tmp)
        tmp->state=0;
}

void k_msleep(int msec)
{
    current->state = SLEEPING;
    current->tts = jiffies + ((msec*HZ)/1000);
    current->ttl = 0;
    //    printk("Appel de ksleep %d %d %d\n",current->tts,jiffies,current->ttl);

    __asm__("int $0x68");
}

static unsigned long loops_per_sec = 1 << 12;

void arch_loop_delay(unsigned loop)
{

    int d0;
    __asm__ __volatile__("jmp 1f\n"
            ".align 16\n"
            "1: jmp 2f\n"
            ".align 16\n"
            "2: decl %0\n"
            "jns 2b\n"
            :"=&a"(d0)
            :"0"(loop));
}


void udelay(unsigned long usecs)
{
    return;
    usecs = (usecs * loops_per_sec) / 1000000;
    arch_loop_delay(usecs);
}
