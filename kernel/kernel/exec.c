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
#include <mem.h>
#include <vfs.h>

#define LATCH (1193180/HZ)

#define PROCESS_EXITING  (struct process*) 0x1

extern char user_text_addr[];
extern char user_data_addr[];
extern char user_const_data_addr[];
extern char user_stack_addr[];
extern char user_env_addr[];


int fork_exec(const char * name, int console, int block)
{
    struct process * p;
    struct MemProc m;
    struct fichier aBinaryFile;
    int pid;
    int res;
    ssize_t aSize;
    int nb_code_pages;
    unsigned long flags;

    memset(&aBinaryFile, 0, sizeof(struct fichier));
    aBinaryFile.owner = proc0;

    res = vfs_open(&aBinaryFile, name, O_RDONLY);
    if (res != 0) return -1;

    aSize = aBinaryFile.size;
    if (aSize <= 0) {
        if (aBinaryFile.close)
            aBinaryFile.close(&aBinaryFile);
        return -1;
    }

    p = create_process(0);
    if (p == NULL) {
        if (aBinaryFile.close)
            aBinaryFile.close(&aBinaryFile);
        return -1;
    }
    pid = p->pid;

    nb_code_pages = (aSize + PAGE_SIZE - 1) / PAGE_SIZE + 4;
    if (nb_code_pages < 10)
        nb_code_pages = 10;

    m.In.NumProcess=pid;
    m.In.NbCodePage=nb_code_pages;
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
    p->signal_parent = block ? 1 : 0;
    p->priority=5;
    p->console = console;
    p->wait_fils=0;
    p->wait_for_wait=0;
    p->nb_fils=0;
    p->fils_waiting=NULL;

    res = aBinaryFile.read((void*) m.Out.CodeEntry, aSize ,&aBinaryFile);
    if (res!=aSize) goto close_clean_and_return;

    if ((size_t)(nb_code_pages * PAGE_SIZE) > (size_t)aSize)
        memset((char *) m.Out.CodeEntry + aSize, 0, (nb_code_pages * PAGE_SIZE) - aSize);

    if (aBinaryFile.close)
        aBinaryFile.close(&aBinaryFile);

    create_fichier(p);
    kernel_clean(&m);

    mutex_init(&(p->mutex_wait),UNLOCKED);
    mutex_init(&(p->mutex_wait2),LOCKED);
    mutex_init(&(p->mutex_wait3),LOCKED);

    flags = irq_disable();
    current->nb_fils++;
    p->state = RUNNING;
    if (block)
        go_to_sleep(0);
    irq_restore(flags);

    return pid;

close_clean_and_return:
    if (aBinaryFile.close)
        aBinaryFile.close(&aBinaryFile);

    kernel_clean(&m);
    process_exit(p);
    return -1;
}

