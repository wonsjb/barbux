/* $Id: syscall.c,v 1.14 2006/11/12 11:34:06 barbux Exp $ */

#include <process.h>
#include <erreur.h>
#include <stdio.h>
#include <barbux.h>
#include <fichier.h>
#include <fat12.h>
#include <floppy.h>
#ifndef BVM
#include <mem.h>
#endif
#include <string.h>
#include <memzone.h>
#include <socket.h>
#include <console.h>
#include <clavier.h>
#include <paging.h>
#include <kalloc.h>
#include <stat.h>
#include <features.h>
#include <process.h>
#include <fs.h>
#include <interrupt.h>
#include <rbmap.h>

static int is_valid_user_range(const void *ptr, size_t len)
{
    uint32_t start = (uint32_t) ptr;
    if (ptr == NULL || start < (uint32_t) DYNAMIC_RAM_OFFSET || start >= 0xC0000000U)
        return 0;
    if (len > 0 && (start + len < start || start + len > 0xC0000000U))
        return 0;
    return 1;
}

static int copy_user_string(char *dst, const char *src, size_t max_len)
{
    size_t i;
    if (max_len == 0 || !is_valid_user_range(src, 1))
        return -1;
    for (i = 0; i < max_len - 1; i++)
    {
        if (!is_valid_user_range(src + i, 1))
            return -1;
        dst[i] = src[i];
        if (dst[i] == '\0')
            return 0;
    }
    dst[max_len - 1] = '\0';
    return 0;
}
#undef STRACE

#ifdef STRACE
#define SYSENTRY printk("Entry in %s\n",__FUNCTION__);
#define SYSEND printk("Leaving %s\n",__FUNCTION__);
#else
#define SYSENTRY
#define SYSEND
#endif


int do_sleep(unsigned long time)
{
    get_system_cr3();
    go_to_sleep(time * 1000);
    get_user_cr3();
    return 0;
}

int do_usleep(unsigned long time)
{
    get_system_cr3();
    go_to_sleep(time);
    get_user_cr3();
    return 0;
}

int do_putchar(char ch)
{
    // This call is obsolete
    return 0;
}

char do_getchar(int block)
{
    // This call is obsolete
    return 0;

}

int do_geterreur(char * dest)
{
    int pid;

    if (!is_valid_user_range(dest, 500))
        return -1;

    get_system_cr3();
    pid = current->pid;
    get_user_cr3();

    get_erreur(dest,pid);
    return 0;
}

int do_console_create()
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=add_console();
    set_owner(i,current->uid);
    get_user_cr3();
    return i;
}

int do_console_destroy(int console)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    if((current->uid != 0)&&(current->uid != get_owner(console))) {
        get_user_cr3();
        return -1;
    }
    i=del_console(console);
    get_user_cr3();
    return i;
}

int do_exec(const char * file,int console,int block)
{
    char local_name[256];
    int pid;

    if (copy_user_string(local_name, file, sizeof(local_name)) != 0)
        return -1;

    get_system_cr3();
    SYSENTRY;

    pid = fork_exec(local_name, console, block);

    get_user_cr3();
    return pid;
}

void do_exit(int ret)
{
    get_system_cr3();
    SYSENTRY;

    if (current->wait_for_wait != 0 && current->parent != NULL && current->parent->state != MORT)
    {
        unsigned long flags;
        struct process *parent = current->parent;
        current->ret_val = ret;

        mutex_lock(parent->mutex_wait);
        flags = irq_disable();
        if (parent->state != MORT)
        {
            parent->fils_waiting = current;
            parent->nb_fils--;
            if (parent->wait_fils == 1)
                mutex_unlock(parent->mutex_wait2);
            irq_restore(flags);
            mutex_lock(parent->mutex_wait3);
        }
        else
        {
            irq_restore(flags);
            mutex_unlock(parent->mutex_wait);
        }
    }

    process_exit(current);
    /* NOTREACHED */
}

int do_kill(int pid)
{
    struct process * p;
    int ret = 0;

    get_system_cr3();
    SYSENTRY;

    p = get_process(pid);
    if (p == NULL) {
        ret = -2;
        goto out;
    }

    if ((current->uid !=0) && (current->uid!=p->uid)) {
        ret = -1;
        goto out;
    }

    process_exit(p);

out:
    SYSEND;
    get_user_cr3();
    return ret;
}

int do_getpid(void)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=current->pid;
    get_user_cr3();
    return i;
}

int do_getuid(void)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=current->uid;
    get_user_cr3();
    return i;
}

int do_setuid(int uid)
{
    get_system_cr3();
    SYSENTRY;
    if(current->uid != 0)
    {
        get_user_cr3();
        return -1;
    }
    current->uid = uid;
    get_user_cr3();

    return 0;
}

int do_addpriority(int incr)
{
    get_system_cr3();
    SYSENTRY;
    if (current->uid !=0 && incr <0)
    {
        get_user_cr3();
        return -1;
    }
    get_user_cr3();
    return 0;
}

int do_mount(const char * fs, const char * device, const char * destination, const char * options)
{
    int i;
    char fs_local[255];
    char dest_local[255];
    if (copy_user_string(fs_local, fs, sizeof(fs_local)) != 0 ||
        copy_user_string(dest_local, destination, sizeof(dest_local)) != 0)
        return -1;

    get_system_cr3();
    SYSENTRY;

    struct fs_driver * fs_mounted = get_fs_by_name(fs_local);

    struct block_dev * block_device = NULL;
    if (device!=NULL)
    {
        // TODO: find the block_device with the device name
    }

    i=vfs_mount(dest_local, fs_mounted, block_device);

    get_user_cr3();
    return i;
}

int do_socket(int type, unsigned short port)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=socket_create(type, port);
    get_user_cr3();
    return i;
}

int do_open(char * file, int type)
{
    int i,j;
    char local_name[256];

    if (copy_user_string(local_name, file, sizeof(local_name)) != 0)
        return -1;

    get_system_cr3();
    SYSENTRY;

    i=get_first_libre(current->fichier);

    if (i==-1)
    {
        get_user_cr3();
        return -1;
    }

    //    printk("do_open .. %s\n", local_name);
    current->fichier[i] = (struct fichier*)kalloc(sizeof(struct fichier));
    if (current->fichier[i] == NULL)
    {
        get_user_cr3();
        return -1;
    }
    memset(current->fichier[i], 0, sizeof(struct fichier));
    current->fichier[i]->nb = i;
    current->fichier[i]->owner = current;

    j=vfs_open(current->fichier[i],local_name,type);

    if(j<0)
    {
        // If an error occurs, free what has to be freed
        kfree(current->fichier[i]);
        current->fichier[i] = NULL;
        // In case of error, return the error number
        i=j;
    }

    SYSEND;
    get_user_cr3();
    return i;

}

int do_read(int fd, char * dest,int nb)
{
    int i;


    if(fd<0 || fd > (NB_FICHIER-1))
    {
        return -2;
    }
    if (nb < 0)
        return -1;
    if (nb == 0)
        return 0;
    if (!is_valid_user_range(dest, (size_t) nb))
        return -1;

    get_system_cr3();
    SYSENTRY;
    //printk("Entry in read %d,%x,%d \n",fd,dest,nb);
    if(current->fichier[fd] == NULL)
    {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd]->read == NULL)
    {
        get_user_cr3();
        return -3;
    }
    i=current->fichier[fd]->read(dest,nb,current->fichier[fd]);

    //printk("End of read: %d\n", i);
    SYSEND;
    get_user_cr3();
    return i;
}

int do_write(int fd, char * src,int nb)
{
    int i;
    if(fd<0 || fd > (NB_FICHIER-1))
    {
        return -2;
    }
    if (nb < 0)
        return -1;
    if (nb == 0)
        return 0;
    if (!is_valid_user_range(src, (size_t) nb))
        return -1;

    get_system_cr3();
    SYSENTRY;

    if(current->fichier[fd] == NULL)
    {
        SYSEND;
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd]->write == NULL)
    {
        SYSEND;
        get_user_cr3();
        return -3;
    }

    i=current->fichier[fd]->write(src,nb,current->fichier[fd]);

    SYSEND;

    get_user_cr3();
    return i;
}

int do_seek(int fd,int deplac, int mode)
{
    int i = 0;
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1)) {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd] == NULL) {
        get_user_cr3();
        return -2;
    }
    if(mode == 1)
    {
        current->fichier[fd]->pos = deplac;
    }
    else if(mode == 2)
    {
        current->fichier[fd]->pos+=deplac;
    }
    else if(mode == 3)
    {
        current->fichier[fd]->pos = current->fichier[fd]->size - deplac;
    }
    get_user_cr3();
    return i;
}

int do_close(int fd)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    if(fd<0 || fd > (NB_FICHIER-1))
    {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd] == NULL)
    {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd]->close == NULL)
    {
        get_user_cr3();
        return -3;
    }
    i=current->fichier[fd]->close(current->fichier[fd]);
    kfree(current->fichier[fd]);
    current->fichier[fd]=NULL;
    get_user_cr3();
    return i;
}

int do_pipe(int uid)
{
    return -1;
}

void * do_page_alloc(void * dest)
{
    void * addr = NULL;

    if (!is_valid_user_range(dest, PAGE_SIZE))
        return NULL;

    get_system_cr3();

    SYSENTRY;

#ifndef BVM
    if (page_alloc((pg_entry_t **) mm_get_cr3 (current->space), dest) != 0)
    {
        addr = (void *) 2;    /* Compat with kpage_alloc() */
    }
    else
    {
        addr = dest;
        page_add_flags((pg_entry_t **) mm_get_cr3 (current->space), dest, PG_TABLE_US);
    }
#endif

#ifdef STRACE
    printk("do_page_alloc(0x%x) returned : 0x%x\n",dest,addr);
#endif
    SYSEND;

    get_user_cr3();
    return addr;
}

void do_page_free(void * dest)
{
    if (!is_valid_user_range(dest, PAGE_SIZE))
        return;

    get_system_cr3();
    SYSENTRY;
#ifndef BVM
    if (page_used((pg_entry_t **) mm_get_cr3(current->space), dest))
        page_free((pg_entry_t **) mm_get_cr3(current->space), dest);
#endif
    get_user_cr3();
}

void * do_page_partage(int clef,void * dest)
{
    get_system_cr3();
    printk("do_page_partage not implemented");
    get_user_cr3();
    return NULL;
}

int do_gettime(void)
{
    int i;
    get_system_cr3();
    i=(int)(current->utime / HZ);
    get_user_cr3();
    return i;
}

int do_uptime(void)
{
    return(jiffies / HZ);
}

int do_P(struct semaphore * s)
{
    unsigned long flags;
    int sid;

    if (!is_valid_user_range(s, sizeof(struct semaphore)))
        return -1;

    flags = irq_disable();
    if((s->mutex)>0)
    {
        (s->mutex)--;
        irq_restore(flags);
        return 0;
    }
    else
    {
        sid = s->sid;
        get_system_cr3();
        current->semaphore = sid;
        go_to_sleep(0);
        get_user_cr3();
        irq_restore(flags);
        return 0;
    }
}

int do_V(struct semaphore * s)
{
    unsigned long flags;
    int sid;
    int val;

    if (!is_valid_user_range(s, sizeof(struct semaphore)))
        return -1;

    flags = irq_disable();
    s->mutex++;
    val = s->mutex;
    sid = s->sid;
    get_system_cr3();
    if(val <= 1)
    {
        struct process * buf = current->suiv;
        while(buf != current)
        {
            if (buf->state == SLEEPING && buf->semaphore == sid)
            {
                wake_up(buf);
                buf->semaphore = 0;
                get_user_cr3();
                s->mutex--;
                get_system_cr3();
                break;
            }
            buf = buf->suiv;
        }
    }
    get_user_cr3();
    irq_restore(flags);
    return 0;
}

int do_fcntl(int fd,int cmd)
{
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1))
    {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd] == NULL)
    {
        get_user_cr3();
        return -2;
    }

    if(cmd & BLOCK_FLAG)
    {
        current->fichier[fd]->block = 1;
    }
    else
    {
        current->fichier[fd]->block = 0;
    }
    get_user_cr3();
    return 0;
}


int do_file()
{
    return 0;
}

int do_get_free_sem()
{
    static int sem=0;
    sem++;
    return sem;
}

int do_get_used_mem()
{
    int Used;
    get_system_cr3();
#ifndef BVM
    Used = (int) minfo.used_pages;
#else
    Used = 0;
#endif
    get_user_cr3();
    return Used;
}

int do_get_processes(struct procinfo * pi)
{
    int NbProc;
    struct process * p;
    unsigned long flags;

    get_system_cr3();
    flags = irq_disable();
    p = current;
    NbProc = 1;
    while((p = p->suiv) != current)
    {
        NbProc++;
    }

    if(pi == NULL)
    {
        irq_restore(flags);
        get_user_cr3();
        return NbProc;
    }
    else
    {
        int i = 0;
        struct procinfo * tmp;

        if (!is_valid_user_range(pi, (size_t) NbProc * sizeof(struct procinfo)))
        {
            irq_restore(flags);
            get_user_cr3();
            return -1;
        }

        tmp = (struct procinfo *) kalloc(NbProc * sizeof(struct procinfo));
        if (tmp == NULL)
        {
            irq_restore(flags);
            get_user_cr3();
            return -1;
        }

        p = current;
        do
        {
            tmp[i].pid = p->pid;
            tmp[i].uid = p->uid;
            tmp[i].priority = p->priority;
            tmp[i].time = p->utime / HZ;
            tmp[i].console = p->console;
            tmp[i].state = p->state;
            i++;
            p = p->suiv;
        }
        while(p != current && i < NbProc);
        irq_restore(flags);

        int j;
        for (j = 0; j < i; j++)
        {
            struct procinfo pf = tmp[j];
            get_user_cr3();
            memcpy(&pi[j], &pf, sizeof(struct procinfo));
            get_system_cr3();
        }
        kfree(tmp);
        get_user_cr3();
        return i;
    }
}

int do_wait_child()
{
    return 0;
}

int do_setxy(int x, int y)
{
    // On vérifie que x et y soient dans la bonne zone
    if(x < 0 || x > 80 || y < 0 || y > 25)
        return -1;
    get_system_cr3();

    set_console_xy(current->console, x, y);

    get_user_cr3();

    return 0;
}

int do_getconsole()
{
    int c;
    get_system_cr3();
    c = current->console;
    get_user_cr3();
    return c;
}

int do_wait(int bloc)
{
    int i;
    unsigned long flags;
    get_system_cr3();
    flags = irq_disable();
    if(bloc == 0 && current->fils_waiting==NULL)
    {
        irq_restore(flags);
        get_user_cr3();
        return 0x80000000;
    }
    if(current->fils_waiting!=NULL)
    {
        i=current->fils_waiting->ret_val;
        current->fils_waiting = NULL;
        irq_restore(flags);
        mutex_unlock(current->mutex_wait3);
        mutex_unlock(current->mutex_wait);
        get_user_cr3();
        return i;
    }
    if(bloc == 1 && current->fils_waiting==NULL)
    {
        current->wait_fils=1;
        mutex_lock(current->mutex_wait2);
        i=(current->fils_waiting != NULL) ? current->fils_waiting->ret_val : -1;
        current->fils_waiting = NULL;
        current->wait_fils=0;
        irq_restore(flags);
        mutex_unlock(current->mutex_wait3);
        mutex_unlock(current->mutex_wait);
        get_user_cr3();
        return i;
    }
    irq_restore(flags);
    get_user_cr3();
    return -1;
}

int do_addip(char * namedev, char * nameip, int id, unsigned int ip)
{
    char buf[50];
    char buf2[50];
    int i;
    if (copy_user_string(buf, namedev, sizeof(buf)) != 0 ||
        copy_user_string(buf2, nameip, sizeof(buf2)) != 0)
        return -1;
    get_system_cr3();
    //    printk("addip : dev: %s, id=%d, name:%s, ip=%x\n",buf, id, buf2, ip);
    i=do_add_ip(buf, buf2, id, ip);
    get_user_cr3();
    return i;
}

int do_rawip(int ip, char * data, int length)
{
    get_system_cr3();
    if(current->uid == 0)
    {
        // Ajout du paquet à la liste
        printk("Ecriture du paquet\n");
        get_user_cr3();
        return 1;
    }
    get_user_cr3();
    return 0;
}

int do_ioctl(int fd,int call,void * param)
{
    int i;


    if(fd<0 || fd > (NB_FICHIER-1))
    {
        return -2;
    }

    get_system_cr3();
    SYSENTRY;
    //    printk("ioctl : %d %d \n",fd,call);
    if(current->fichier[fd] == NULL)
    {
        get_user_cr3();
        return -2;
    }
    if(current->fichier[fd]->ioctl == NULL)
    {
        get_user_cr3();
        return -3;
    }

    i=current->fichier[fd]->ioctl(call,param,current->fichier[fd]);

    get_user_cr3();
    return i;
}

int do_keymap(char * min, char * maj, char * altg)
{
    int i;

    if (!is_valid_user_range(min, 128) ||
        !is_valid_user_range(maj, 128) ||
        !is_valid_user_range(altg, 128))
        return -1;

    i = load_keymap(min, maj, altg);
    return i;
}

