/* $Id: process.c,v 1.13 2006/11/11 16:50:44 rmp91 Exp $ */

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
#include <mem.h>
#include <paging.h>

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
struct process *proc0;

/* The Grim Reaper */
static struct process *reaper_proc;
static struct process *reapers_list;
static void reaper_thread(void);

/* The real sleep() function */
static int sleep(int timeout, int state);

/*
 * get_free_kernel_pid()
 *
 * Returns the first free PID < 100 and fill *av with a pointer to the previous process in list
 */

static int get_free_kernel_pid(struct process **av)
{
    struct process * p = proc0;

    while (p->suiv != proc0 && p->pid < 100 && p->pid == p->suiv->pid - 1)
        p = p->suiv;
    
    if (p->pid == 99)
        panic("out of free kthread pid");
    *av = p;
    return (p->pid + 1);
}

/*
 * get_free_user_pid()
 *
 * Returns the first free PID >= 100 and fill *av with a pointer to the previous process in list
 */

static int get_free_user_pid(struct process **av)
{
    struct process * p = proc0;

    while (p->suiv != proc0 && p->pid < 99)
        p = p->suiv;
    while (p->suiv != proc0 && p->pid == p->suiv->pid - 1)
        p = p->suiv;
    /* No need to check p, running out of user PID will only happen with more than 2^31 processes */
    *av = p;
    return ((p->pid < 100) ? 100 : (p->pid + 1));
}


/*
 * get_process()
 *
 * Returns a process' struct giving it's PID (or NULL)
 */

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

/*
 * create_process()
 *
 * Allocate a new process descriptor, inherit things from current
 */


struct process * create_process(int kernel)
{
    int i;
    struct process * tmp;
    struct process * av;
    unsigned long flags;
    void * kstack;

    tmp = (struct process *) kalloc(sizeof(struct process));
    if (tmp == NULL)
        return NULL;

    kstack = kalloc(KSTACK_SZ);
    if (kstack == NULL) {
        kfree(tmp);
        return NULL;
    }

    flags = irq_disable();
    if (kernel==1)
        i = get_free_kernel_pid(&av);
    else
        i = get_free_user_pid(&av);
    memcpy((char*) tmp, (char*) current, sizeof(struct process));
    /* Not yet ready to run */
    tmp->state = STOPPED;
    tmp->pid = i;
    tmp->utime = 0;
    tmp->stime = 0;
    tmp->prev = av;
    tmp->suiv = av->suiv;
    av->suiv->prev = tmp;
    av->suiv = tmp;
    tmp->kernel = kernel;
    tmp->fifo = NULL;
    tmp->error_desc = NULL;
    tmp->_errno = 0;
    tmp->fichier = NULL;
    tmp->space = NULL;
    tmp->parent = NULL;
    tmp->signal_parent = 0;
    tmp->semaphore = 0;
    tmp->nb_fils = 0;
    tmp->fils_waiting = NULL;
    tmp->wait_fils = 0;
    tmp->wait_for_wait = 0;
    tmp->mutex_wait = NULL;
    tmp->mutex_wait2 = NULL;
    tmp->mutex_wait3 = NULL;
    tmp->value = NULL;
    /* Scheduler data: no timeout and full ttl */
    tmp->timeout = 0;
    tmp->tts = 0;
    tmp->ttl = tmp->priority;
    tmp->stack = ((unsigned long) kstack) + KSTACK_SZ;

    irq_restore(flags);

    return tmp;
}

/*
 * process_exit()
 *
 * Terminates a given process
 */

void process_exit(struct process *p)
{
    unsigned long flags;
    struct process *child;

    if (p == NULL || p == proc0)
        return;
 
    printk("process_exit(): terminating PID %d\n", p->pid);
 
    /* Move process out of process list and reparent children */
    flags = irq_disable();
    p->state = MORT;
    p->prev->suiv = p->suiv;
    p->suiv->prev = p->prev;
    child = proc0->suiv;
    while (child != proc0) {
        if (child->parent == p) {
            child->parent = proc0;
            child->signal_parent = 0;
            child->wait_for_wait = 0;
        }
        child = child->suiv;
    }
    irq_restore(flags);

    /* Free process ressources */
    if (p->fifo != NULL)
        file_remove(p->fifo, p);
    if (p->error_desc != NULL) {
        kfree(p->error_desc);
        p->error_desc = NULL;
    }
    if (p->kernel == 0)
        detruire_fichier(p);
    
    flags = irq_disable();

    /* Signal parent */
    if (p->signal_parent && p->parent != NULL && p->parent->state != MORT)
        wake_up(p->parent);
    
    /* Put process on reaper's list */
    p->prev = NULL;
    p->suiv = reapers_list;
    if (p->suiv)
        p->suiv->prev = p;
    reapers_list = p;

    /* Wake up the serial killer */
    if (reaper_proc != NULL)
        wake_up(reaper_proc);

    /* If we are terminating current, force a schedule while IF=0 */
    if (p == current)
        kschedule();

    irq_restore(flags);
}

/*
 * proc0_init()
 *
 * Handcraft the process 0 struct
 */

void proc0_init()
{
    proc0 = &_proc0;
    current = proc0;

    memset(proc0, 0, sizeof(struct process));
    
    proc0->kernel = 1;
    proc0->uid = 0;
    proc0->pid = 0;
    proc0->priority = 1;
    proc0->utime = 0;
    proc0->stime = 0;
    proc0->ttl = 1;
    proc0->semaphore = 0;
    proc0->state = RUNNING;
    proc0->prev = proc0;
    proc0->suiv = proc0;
    proc0->fichier = NULL;
    proc0->wait_fils = 0;
    proc0->wait_for_wait = 0;
    proc0->nb_fils = 0;
    proc0->fils_waiting = NULL;
    mutex_init(&(proc0->mutex_wait), UNLOCKED);
    mutex_init(&(proc0->mutex_wait2), LOCKED);
    mutex_init(&(proc0->mutex_wait3), LOCKED);
    proc0->space = init_proc0_space();
}

/*
 * kernel_thread()
 *
 * Create a new kernel thread
 */

int kernel_thread(void(*func)(void))
{
    struct process * p;
    unsigned long flags;

    flags = irq_disable();

    p = create_process(1);

    p->parent = current;
    p->signal_parent = 0;
    p->semaphore = 0;
    p->priority = 50;
    p->fichier = NULL;
    p->wait_fils = 0;
    p->wait_for_wait = 0;
    p->nb_fils = 0;
    p->fils_waiting = NULL;
    mutex_init(&p->mutex_wait,UNLOCKED);
    mutex_init(&p->mutex_wait2,LOCKED);
    mutex_init(&p->mutex_wait3,LOCKED);
    /* Same address space for all kernel threads */
    p->space = proc0->space;

    current->nb_fils++;
    
    /* Let arch-dep code init the low level stuff */
    init_hardware_context(p, (vaddr_t) func, 0);

    p->state = RUNNING;
    printk("Process nb %d is alive...\n", p->pid);

    irq_restore(flags);
    
    return p->pid;
}

/*
 * reaper_init()
 *
 * Create the Grim Reaper
 */

static void reaper_thread(void)
{
    unsigned long flags;
    struct process *p;

    while (1) {
        flags = irq_disable();
        while (reapers_list == NULL)
            go_to_sleep(0);
        p = reapers_list;
        reapers_list = p->suiv;
        if (reapers_list)
            reapers_list->prev = NULL;
        irq_restore(flags);

        if (p->kernel == 0 && p->space != NULL && p->space != proc0->space) {
#ifndef MM_NG
            vaddr_t e = (p->stack - KSTACK_SZ) & 0xfffff000;
            pg_entry_t **cr3 = (pg_entry_t **) mm_get_cr3(p->space);
            while (e < p->stack) {
                if (page_used(cr3, (void *) e))
                    page_unmap(cr3, (void *) e);
                e += PAGE_SIZE;
            }
#endif
            mm_delete_space(p->space);
        }
        if (p->mutex_wait) mutex_destroy(p->mutex_wait);
        if (p->mutex_wait2) mutex_destroy(p->mutex_wait2);
        if (p->mutex_wait3) mutex_destroy(p->mutex_wait3);
        if (p->stack)
            kfree((void *)(p->stack - KSTACK_SZ));
        kfree(p);
    }
}

void reaper_init(void)
{
    int pid;

    /* Empty list */
    reapers_list = NULL;
    reaper_proc = NULL;
    pid = kernel_thread(reaper_thread);
    reaper_proc = get_process(pid);
}

/*
 * go_to_sleep()
 *
 * put current in sleep state until wake_up() is called or timeout
 */

int go_to_sleep(int timeout)
{
    return sleep(timeout, SLEEPING);
}

/*
 * go_to_sleep_value()
 *
 * Put current in sleep state, return p->value
 */

int go_to_sleep_value(int timeout, void **p_value)
{
    int i;

    i = go_to_sleep(timeout);
    *p_value = current->value;
    return i;
}


/*
 * sleep()
 *
 * Put current in given sleep state for a delay (0 = until something wake it up)
 */

static int sleep(int timeout, int state)
{
    unsigned long flags;
    int ret;

    flags = irq_disable();

    if (current == proc0)
        panic("sleep(): idle process trying to sleep!");
    if (current->tts != 0)
        panic("sleep(): tts of running process should be 0! (current->tts = %d)", current->tts);

    current->state = state;
    if (timeout > 0) {
        unsigned long ticks = ((unsigned long) timeout * HZ + 999) / 1000;
        if (ticks == 0)
            ticks = 1;
        current->tts = jiffies + ticks;
        if (current->tts == 0)
            current->tts = 1;
    }
    current->timeout = 0;

    /* current is now sleeping, force a reschedule with IF=0 to prevent wakeup races */
    kschedule();

    ret = current->timeout;
    current->timeout = 0;
    irq_restore(flags);
    
    return ret;
}

/*
 * uninterruptible_sleep()
 *
 * Put current in sleep for a delay, do not wake up until timeout
 */

void uninterruptible_sleep(int timeout)
{
    if (timeout <= 0)
        panic("uninterruptible_sleep(): 0 or less value would make process sleep forever!");
    
    sleep(timeout, UNINTERRUPTIBLE);
}

/*
 * wake_up()
 *
 * Wake up a sleeping process
 */

void wake_up(struct process * p)
{
    unsigned long flags;

    if (p == NULL)
        return;
    
    flags = irq_disable();

    /* If process is dead, running or uninterruptible, bail out */
    if (p->state != SLEEPING) 
        goto out;

    p->state = RUNNING;
    p->tts = 0;
out:
    irq_restore(flags);
}

/*
 * wake_up_value()
 *
 * Wake up a process, pass him a given value
 */

void wake_up_value(struct process * p, void * value)
{
    unsigned long flags;

    if (p == NULL)
        return;
 
    flags = irq_disable();

    /* If process is dead, running or uninterruptible, bail out */
    if (p->state != SLEEPING)  {
        goto out;
    }

    p->value = value;
    p->state = RUNNING;
    p->tts = 0;
out:
    irq_restore(flags);
}


/*
 * wake()
 *
 * Wake up a process given his PID
 */

void wake(int pid)
{
    struct process *p = get_process(pid);
    if (p != NULL)
        wake_up(p);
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

