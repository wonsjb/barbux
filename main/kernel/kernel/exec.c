/* $Id: exec.c,v 1.1 2006/10/24 17:57:34 barbux Exp $ */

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

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern char user_text_addr[];
extern char user_data_addr[];
extern char user_const_data_addr[];
extern char user_stack_addr[];
extern char user_env_addr[];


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

    sti();

    return pid;
}

