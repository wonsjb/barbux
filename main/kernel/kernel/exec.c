/* $Id: exec.c,v 1.5 2006/11/11 16:50:43 rmp91 Exp $ */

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
#include <vfs.h>

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern char user_text_addr[];
extern char user_data_addr[];
extern char user_const_data_addr[];
extern char user_stack_addr[];
extern char user_env_addr[];


int fork_exec(const char * name, int console)
{
    struct process * p;
    struct MemProc m;
    struct fichier aBinaryFile;
    int i;
    int pid;
    int res;
    ssize_t aSize;

    cli();
    p = create_process(0);
    sti();
    pid = p->pid;

    m.In.NumProcess=pid;
    m.In.NbCodePage=10;
    m.In.CodeEntry=(void*) user_text_addr;
    m.In.NbDataPages=0;
    m.In.DataEntry=(void*) user_data_addr;
    m.In.NbStackPages=10;
    m.In.StackEntry=(void*) user_stack_addr;


    p->implant.code=(void*) user_text_addr;
    p->implant.data=(void*) user_data_addr;
    p->implant.constdata=(void*) user_const_data_addr;
    p->implant.pile=(void*) user_stack_addr;
    p->implant.env=(void*) user_env_addr;

    create_mem_process(&m,p);
    init_hardware_context(p, (vaddr_t) user_text_addr, ((unsigned long) user_stack_addr) + 0x9fec);

    p->semaphore = 0;
    p->parent = current;
    p->signal_parent = 0;
    p->priority=5;
    p->console = console;
    p->wait_fils=0;
    p->wait_for_wait=0;
    p->nb_fils=0;
    p->fils_waiting=NULL;

    aBinaryFile.owner = proc0;

    res = vfs_open(&aBinaryFile,name,O_RDONLY);
    if (res!=0) goto clean_and_return;

    aSize = aBinaryFile.size;
    if (aSize<0) goto close_clean_and_return;

    res = aBinaryFile.read((void*) m.Out.CodeEntry, aSize ,&aBinaryFile);
    if (res!=aSize) goto close_clean_and_return;

    create_fichier(p);
    i=kernel_clean(&m);

    mutex_init(&(p->mutex_wait),UNLOCKED);
    mutex_init(&(p->mutex_wait2),LOCKED);
    mutex_init(&(p->mutex_wait3),LOCKED);

    current->nb_fils++;

    p->state=RUNNING;
    return pid;

close_clean_and_return:
    aBinaryFile.close(&aBinaryFile);

clean_and_return:
    kernel_clean(&m);
    process_exit(p);
    return -1;
}

