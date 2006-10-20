/* $Id: syscall.c,v 1.11 2006/10/20 16:50:18 barbux Exp $ */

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

#define SYSTEM 3

static char buffer_name[256];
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
    unsigned long tmp;
    tmp=time;
    tmp *= HZ;
    tmp+=jiffies;
    get_system_cr3();
    current->state=SLEEPING;
    current->tts=tmp;
    current->ttl = 0;
    get_user_cr3();
    reschedule=1;
    return 0;
}

int do_usleep(unsigned long time)
{
    unsigned long tmp;
    tmp=time;
    tmp *= HZ;
    tmp /=1000;
    tmp+=jiffies;
    get_system_cr3();
    current->state=SLEEPING;
    current->tts=tmp;
    current->ttl = 0;
    get_user_cr3();
    reschedule=1;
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
    if((current->uid != 0)&&(current->uid != get_owner(console))) return -1;
    i=del_console(console);
    get_user_cr3();
    return i;
}

int do_exec(const char * file,int console,int block)
{
    strncpy(buffer_name,file,250);
    get_system_cr3();
    SYSENTRY;

    struct fichier aFile;
    aFile.owner = current;
    int res = vfs_open(&aFile,buffer_name,O_RDONLY);
    if(res!=0) goto error_return;

    struct stat aStat;
    res = aFile.fstat(&aStat,&aFile);
    if(res!=0) goto error_close;

    ssize_t size = aStat.st_size;
    if(size<0) goto error_close;
    printk("size of file %s : %d\n", buffer_name, size);

    // Alocation of the memory for the process
    char * buf = kalloc(size);
    if(!buf) goto error_close;

    res = aFile.read(buf, size ,&aFile);
    while(1);
    if(res!=size) goto error_free;

    int pid = user_process(buf,size,0);

    // do some clean up...
    aFile.close(&aFile);
    kfree(buf);

    if(block && pid>0)
    {
        go_to_sleep(0);
    }
    get_user_cr3();
    return pid;

error_free:
    kfree(buf);
error_close:
    aFile.close(&aFile);
error_return:
    get_user_cr3();
    return -1;

}

void do_exit(int ret)
{
    get_system_cr3();
    SYSENTRY;

    if(current->wait_for_wait == 0)
    {

        free_process(current);
        current = NULL;

        //    current->state=MORT;
        //    current->ttl=0;
        reschedule=1;
        SYSEND;
        return;
    }

    current->ret_val = ret;

    mutex_lock(current->parent->mutex_wait);
    current->parent->fils_waiting=current;

    current->parent->nb_fils--;
    if (current->parent->wait_fils==1) mutex_unlock(current->parent->mutex_wait2);

    mutex_lock(current->parent->mutex_wait3);

    //    current->state=MORT;
    //    current->ttl=0;
    free_process(current);
    current = NULL;
    reschedule=1;
    SYSEND;
    return;
}

int do_kill(int pid)
{
    struct process * p;
    get_system_cr3();
    SYSENTRY;
    p=get_process(pid);
    if(p==NULL) return -2;
    if((current->uid !=0) && (current->uid!=p->uid)) return -1;
    free_process(p);
    get_user_cr3();
    return 0;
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

int do_mount(int mount)
{
    return 0;
}

int do_socket(int type, unsigned short port)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=get_first_libre(current->fichier);
    if (i==-1)
    {
        get_user_cr3();
        return -1;
    }

    i=socket_create(type, port);
    get_user_cr3();
    return i;
}

int do_open(char * file, int type)
{
    int i,j;

    strncpy(buffer_name,file,250);
    get_system_cr3();
    SYSENTRY;

    i=get_first_libre(current->fichier);

    if (i==-1)
    {
        get_user_cr3();
        return -1;
    }

    //    printk("do_open .. %s\n", buffer_name);
    current->fichier[i] = (struct fichier*)kalloc(sizeof(struct fichier));
    current->fichier[i]->nb = i;
    current->fichier[i]->owner = current;

    j=vfs_open(current->fichier[i],buffer_name,type);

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
    int i;
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1)) return -2;
    if(current->fichier[fd] == NULL) return -2;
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
    reschedule = 0;

    get_user_cr3();
    return addr;
}

void do_page_free(void * dest)
{
    get_system_cr3();
    SYSENTRY;
#ifndef BVM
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
    i=(int)(current->time / HZ);
    get_user_cr3();
    return i;
}

int do_uptime(void)
{
    return(jiffies / HZ);
}

int do_P(struct semaphore * s)
{
    if((s->mutex)>0)
    {
        (s->mutex)--;
        return 0;
    }
    else
    {
        get_system_cr3();
        go_to_sleep(0);
        return 0;
    }
}

int do_V(struct semaphore * s)
{
    s->mutex++;
    if(s->mutex==1)
    {
        struct process * buf = current;
        buf=buf->suiv;
        while(buf!=current)
        {
            if (buf->state==SLEEPING && buf->semaphore==s->sid )
            {
                buf->state=SYSTEM;
                buf->semaphore=0;
            }
            buf=buf->suiv;
        }
    }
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
    if(pi == NULL)
    {
        // Choppons le nombre de process
        int NbProc;
        struct process * p;
        get_system_cr3();
        p = current;
        NbProc = 1;
        while((p = p->suiv) != current)
        {
            NbProc++;
        }
        get_user_cr3();
        return NbProc;
    }
    else
    {
        // Achtung!
        int NbProc;
        struct process * p;
        struct procinfo pf;
        get_system_cr3();
        p = current;
        NbProc = 0;
        do
        {
            NbProc++;
            pf.pid = p->pid;
            pf.uid = p->uid;
            pf.priority = p->priority;
            pf.time = p->time / HZ;
            pf.console = p->console;
            pf.state = p->state;
            get_user_cr3();
            memcpy(&pi[NbProc - 1], &pf, sizeof(struct procinfo));
            get_system_cr3();
        }
        while((p = p->suiv) != current);

        get_user_cr3();
        return NbProc;
    }
}

int do_wait_child()
{
    return 0;
}

int do_setxy(int x, int y)
{
    // On vérifie que x et y soient dans la bonne zone
    if(x < 0 || x >= 80 || y < 0 || y >= 25)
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
    get_system_cr3();
    if(bloc == 0 && current->fils_waiting==NULL)
    {
        get_user_cr3();
        return 0x80000000;
    }
    if(current->fils_waiting!=NULL)
    {
        i=current->fils_waiting->ret_val;
        mutex_unlock(current->mutex_wait3);
        mutex_unlock(current->mutex_wait);
        get_user_cr3();
        return i;
    }
    if(bloc == 1 && current->fils_waiting==NULL)
    {
        current->wait_fils=1;
        mutex_lock(current->mutex_wait2);
        i=current->fils_waiting->ret_val;
        current->wait_fils=0;
        mutex_unlock(current->mutex_wait);
        mutex_unlock(current->mutex_wait3);
        get_user_cr3();
        return i;
    }
    get_user_cr3();
    return -1;
}

int do_addip(char * namedev, char * nameip, int id, unsigned int ip)
{
    char buf[50];
    char buf2[50];
    int i;
    strncpy(buf, namedev,49);
    strncpy(buf2, nameip,49);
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

    i = load_keymap(min, maj, altg);
    return i;
}

