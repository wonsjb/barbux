/* $Id: scheduler.c,v 1.3 2006/10/24 20:07:29 rmp91 Exp $ */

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
            p=proc0;
        }

        while(p->state!=RUNNING && p->state!=SYSTEM_WAKE)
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

        p->ttl=p->priority;

        // have we actually changed ?
        if (current != p || current == proc0)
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
    if (current == NULL) goto suite;//{printk("process null\n"); goto suite;}
    if (current == PROCESS_EXITING) goto fin;
    if (current->state==UNINTERRUPTIBLE) goto fin;  // process systeme non interruptible
    if (current_context.cs == 0x10 && !current->kernel && current->state!=SYSTEM_SLEEP) goto fin; // en appel systeme
    if (current->kernel && current->state==STOPPED && self_sleep == 0) goto fin; // un process systeme va bientot se coucher, on le laisse faire
    if (!current->kernel && current->state==SYSTEM_SLEEP && self_sleep == 0) goto fin; // un process user va bientot se coucher, on le laisse faire

suite:

    scheduling=1;
    schedule(&current_context);
    scheduling=0;


fin:

    pic_ack_interrupt(0);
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
    __asm__("movw $0x30,%ax ; ltr %ax;");

}

void init_scheduling()
{
    init_tss();
    proc0_init();
    //    create_process();
    //    create_process();
    cli();
    init_timer();


    /* XXX: we do not use the new IRQ handling */
    set_intr_gate(0x20,&switch_task);
    set_intr_gate(0x68,&switch_task_2);
    pic_enable_interrupt(0);
    //   __asm__("sti");
}

