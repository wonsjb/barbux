/* $Id: scheduler.c,v 1.4 2006/11/11 16:50:44 rmp91 Exp $ */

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
#include <panic.h>
#include <pic.h>
#include <idt.h>
#include <interrupt.h>

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern int piletss_end[];

int self_sleep;
int scheduling;

extern struct tss tss_systeme[] ;

volatile unsigned long jiffies=0;
struct process * current;
extern struct process * proc0;
int reschedule = 0;

void timer_interrupt(unsigned int irq, struct trap_frame *tf);
struct process *schedule(void);
static void update_timeouts(void);

/*
 * schedule()
 *
 * Find a runnable process. Called by assembly code only.
 * Use kschedule() to voluntarly relinquish the CPU in kernel mode.
 */

struct process *schedule (void)
{
    struct process * p;
    int n_running;
    int new_cycle = 0;

again:
    p = proc0->suiv;
    n_running = 0;

    while (p != proc0) {
        if (p->state == RUNNING) {
            n_running++;
            if (p->ttl > 0)
                break;
        }
        p = p->suiv;
    }

    /* No runnable process has enough TTL to run, distribute some */
    if (p == proc0 && n_running > 0 && new_cycle == 0) {
        for (p = proc0->suiv; p != proc0; p = p->suiv) {
            p->ttl = p->priority;
        }
        new_cycle = 1;
        goto again;
    }

    if (p->state != RUNNING) {
        /* Something went REALLY wrong */
        printk("schedule(): selected PID %d, state %d, ttl %d\n", p->pid, p->state, p->ttl);
        printk("schedule(): process list:\n");
        p = proc0;
        do {
            printk("schedule(): pid %d, state %d, ttl %d\n", p->pid, p->state, p->ttl);
            p = p->suiv;
        } while (p != proc0);
        panic("schedule() selected a non runnable process!");
    }

    /* Clear the reschedule flag */
    reschedule = 0;

    /* p is runnable and got some TTL */
    return p;
}

static void init_timer(void)
{
    outb_p(0x36,0x43);
    outb_p(LATCH & 0xff,0x40);
    outb(LATCH >> 8,0x40);
}

static void init_tss(void)
{

    tss_systeme->esp0 = ((int)piletss_end) - 5 * sizeof(int);
    tss_systeme->ss0 = KERNEL_DS;
    __asm__("movw $0x30,%ax ; ltr %ax;");

}

void init_scheduling(void)
{
    init_tss();
    proc0_init();
    reaper_init();
    init_timer();
    register_irq(0, timer_interrupt);
}

/*
 * timer_interrupt()
 *
 * Handler for PIT interrupts
 */

void timer_interrupt(unsigned int irq, struct trap_frame *tf)
{
    jiffies++;

    if ((tf->cs & 0x3) == 0x3)
        get_system_cr3();
    
    /* Update current time and ttl */
    if ((tf->cs & 0x3) == 0x3)
        current->utime++;
    else
        current->stime++;

    if (current != proc0)
        current->ttl--;

    pic_ack_interrupt(irq);

    update_timeouts();

    /* If current process has eaten all his time, call scheduler before returning to user mode */
    if (current->ttl <= 0)
       reschedule = 1;

    if ((tf->cs & 0x3) == 0x3)
        get_user_cr3();
}

/*
 * update_timeouts()
 *
 * Check process for timeout and wake them up if necessary
 */

static void update_timeouts(void)
{
    unsigned long flags;
    struct process *p;
    
    flags = irq_disable();
    p = proc0->suiv;

    while (p != proc0) {
        if ((p->state == SLEEPING || p->state == UNINTERRUPTIBLE)
          && p->tts > 0 && p->tts <= jiffies) {
            p->state = RUNNING;
            p->timeout = 1;
            p->tts = 0;
        }
        p = p->suiv;
    }

    irq_restore(flags);
}

