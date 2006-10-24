/* $Id: process.c,v 1.12 2006/10/24 20:07:29 rmp91 Exp $ */

#include <process.h>
#include <memprocess.h>
#include <stdio.h>
#include <process.h>
#include <kalloc.h>
#include <file.h>
#include <string.h>
#include <console.h>
#include <memzone.h>
#include <panic.h>
#include <interrupt.h>

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern int piletss[];

extern char user_text_addr[];
extern char user_data_addr[];
extern char user_const_data_addr[];
extern char user_stack_addr[];
extern char user_env_addr[];

/* Process 0 (swapper) static struct */
struct process _proc0;
struct process_context _proc0_context;

struct process *proc0;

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
    printk("ebp 0x%x cr3 0x%x cs 0x%x ss 0x%x\n",p->ebp,p->cr3,(unsigned short)p->cs,(unsigned short)p->ss);
    printk("ds 0x%x es 0x%x fs 0x%x gs 0x%x\n",(unsigned short)p->ds,(unsigned short)p->es,(unsigned short)p->fs,(unsigned short)p->gs);
    printk ("cr3 0x%x\n", p->cr3);
}


int get_free_kernel_process(struct process **av)
{
    struct process * p = proc0;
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
    struct process * p = proc0;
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
    struct process *p = proc0->suiv;
    while(p != proc0)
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

void proc0_init()
{
    proc0=&_proc0;
    proc0->context=&_proc0_context;
    current=proc0;
    proc0->kernel =1;
    proc0->uid=0;
    proc0->pid=0;
    proc0->priority=1;
    proc0->time=0;
    proc0->ttl=1;
    proc0->systeme=1;
    proc0->semaphore=0;
    proc0->state=RUNNING;
    proc0->prev=proc0;
    proc0->suiv=proc0;
    proc0->fichier = NULL;
    proc0->wait_fils=0;
    proc0->wait_for_wait=0;
    proc0->nb_fils=0;
    proc0->fils_waiting=NULL;
    mutex_init(&(proc0->mutex_wait),UNLOCKED);
    mutex_init(&(proc0->mutex_wait2),LOCKED);
    mutex_init(&(proc0->mutex_wait3),LOCKED);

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
    if (current == proc0)
        panic("Idle process trying to sleep!");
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
