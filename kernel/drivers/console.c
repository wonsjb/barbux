/* $Id: console.c,v 1.8 2006/11/11 16:50:43 rmp91 Exp $ */

#include <bstdarg.h>
#include <process.h>
#include <stdio.h>
#include <mutex.h>
#include <ioctl.h>
#include <kalloc.h>
#include <vsprintf.h>
#include <devfs.h>
#include <console.h>
#include <features.h>
#include <interrupt.h>

extern int __debug;

console * Console;
console * derniere_console_utilisee;
static int current_console;
mutex_t mutex_printk;
static int super_cons;
int tty_open(int param,struct process * p,int type);

int console_initialized = 0;

#ifdef BVM
/* Until kalloc() is working, we rely on static allocation */
static console initial_console;
static char initial_console_video[2000];
static char initial_console_color[2000];
#endif

int set_owner(int i,int pid)
{
    console * c;
    c=get_console(i);
    if (c==NULL) return -1;
    c->owner = pid;
    return 0;
}

int get_owner(int i)
{
    console * c;
    c=get_console(i);

    if (c==NULL) return -1;

    return c->owner;
}

int is_pending(int i)
{
    console * c;
    c=get_console(i);
    if (c==NULL) return -1;

    return (c->pending != NULL);
}

struct process * get_pending(int i)
{
    console * c;
    c=get_console(i);
    if (c==NULL) return NULL;
    return (c->pending);
}

int set_pending(int i,struct process * pend)
{
    console * c;
    c=get_console(i);
    if (c==NULL) return -1;
    c->pending=pend;
    return 0;
}

char getchar_clavier(int i)
{
    console * c;
    char buf;
    c=get_console(i);
    if (c->touche_in_buffer==0)
    {
        //    printk( "getchar %d ",-1);
        return -1;
    }
    buf=c->buffer_clavier[c->pos_lire];
    c->pos_lire++;
    if(c->pos_lire==BUFFER_SIZE) c->pos_lire = 0;
    c->touche_in_buffer--;
    //    printk( "getchar %d ",buf);
    return buf;
}

int putchar_clavier(char car,int i)
{
    console * c;
    unsigned long flags = irq_disable();
    c=get_console(i);
    if (c == NULL) {
        irq_restore(flags);
        return -1;
    }
    int ival = (int) (unsigned char) car;

    //    if(__debug==1)    printk("putchar %d dans %d => %x\n",ival,i,c);
    if (c->echo==1) putchar(i,car);

    file_write(c->clavier,(void*)ival);

    irq_restore(flags);
    return 0;

    /*
          if (c->touche_in_buffer==BUFFER_SIZE)
          {
          return -1;
          }
          c->buffer_clavier[c->pos_ecrire]=car;
          if (c->echo==1) putchar(i,car);
          c->pos_ecrire++;
          if(c->pos_ecrire==BUFFER_SIZE) c->pos_ecrire = 0;
          c->touche_in_buffer++;
    //    if(__debug==1)    printk("je suis arrivé la, ve vais reveiller %d si %d==1\n",c->read_bloc->pid,c->bloc);
    if (c->bloc==1) wake(c->read_bloc->pid);
    return 0;
    */
}

int get_current_console()
{
    return current_console;
}

int set_current_console(int i)
{
    console * c;
    unsigned long flags = irq_disable();
    c=get_console(i);
    if (c==NULL)
    {
        irq_restore(flags);
        return -1;
    }

    current_console=i;
    flush_console(c);
    irq_restore(flags);
    return 0;
}

void init_console()
{
    mutex_init(&mutex_printk,UNLOCKED);
#ifdef BVM
    Console = (console*) &initial_console;
    Console->couleur = (char*) initial_console_color;
    Console->video = (char*) initial_console_video;
#else
    Console = (console*) kalloc(sizeof(console));
    Console->couleur = (char*) kalloc(2000);
    Console->video = (char*) kalloc(2000);
#endif
    Console->x = 1;
    Console->y = 1;
    Console->prev = Console;
    Console->suiv = Console;
    Console->numero = 0;
    derniere_console_utilisee = Console;
    set_current_console(0);
    Console->current_couleur = 0x07;
    Console->wait = 0;
    clear_console(0);
    Console->touche_in_buffer = 0;
    Console->pos_lire = 0;
    Console->pos_ecrire = 0;
    Console->pending = NULL;
    Console->echo = 0;
    Console->scroll = 1;
    Console->clavier = creer_file(ALL_READ | WRITE_NO_BLOC,10);

    console_initialized = 1;
}

int video_close(struct fichier * file)
{
    (void) file;
    return 0;
}

int video_ioctl(int call, void * param,struct fichier * fich)
{

    return 0;

}

int video_open(int param,struct process * p,int type)
{
    struct fichier * file;
    if(param==2) return tty_open(p->console, p,type);
    file = get_file_descriptor(p);
    if(file == NULL) return -1;
    if(param==1)
    {
        file->read=NULL;
        file->write=NULL;
        file->close=video_close;
        file->ioctl=video_ioctl;
        return file->nb;
    }
    return -1;
}

int tty_open(int param,struct process * p,int type)
{
    struct fichier * file;
    file = get_file_descriptor(p);
    if (file == NULL) return -1;
    if((type & O_RDONLY) != 0)
    {
        file->read = user_console_read;
    } else file->read = NULL;
    if((type & O_WRONLY) != 0)
    {
        file->write = user_console_write;
    } else file->write = NULL;
    file->ioctl = user_console_ioctl;
    file->close = user_console_close;
    file->data = get_console(param);
    file->block = 1;
    file->timeout = 0;

    return file->nb;
}

void init_console_drivers()
{
    /*devfs_register("video",video_open,1);
    devfs_register("tty",video_open,2);
    devfs_register("tty0",tty_open,0);*/
}

static int get_first_libre_console(console ** prevnew)
{
    console * c;
    int i=1;
    c=Console;
    c=c->suiv;
    while(i==(c->numero))
    {
        i++;
        c=c->suiv;
    }
    (*prevnew)=c->prev;
    return i;
}


int add_console()
{
    int i;
    char buf[50];
    console * curr;
    console * prev;
    console * suiv;
    unsigned long flags;

    curr=(console*)kalloc(sizeof(console));
    if (curr == NULL) return -1;
    curr->video=(char*)kalloc(2000);
    curr->couleur=(char*)kalloc(2000);
    curr->clavier = creer_file(ALL_READ | WRITE_NO_BLOC,10);
    if (curr->video == NULL || curr->couleur == NULL || curr->clavier == NULL) {
        if (curr->video) kfree(curr->video);
        if (curr->couleur) kfree(curr->couleur);
        if (curr->clavier) destroy_file(curr->clavier);
        kfree(curr);
        return -1;
    }

    flags = irq_disable();
    i=get_first_libre_console(&prev);
    suiv=prev->suiv;
    curr->x=1;
    curr->y=1;
    curr->current_couleur = 0x07;
    curr->touche_in_buffer=0;
    curr->pos_lire=0;
    curr->pos_ecrire=0;
    curr->prev=prev;
    curr->suiv=suiv;
    curr->numero=i;
    curr->wait = 0;
    curr->pending = NULL;
    prev->suiv=curr;
    suiv->prev=curr;
    curr->echo=0;
    curr->scroll=1;
    clear_console(i);
    irq_restore(flags);
    sprintf(buf,"tty%d",i);
    (void) buf;
    //devfs_register(buf,tty_open,i);
    return i;
}


console * get_console(int i)
{
    console * c = Console;
    //if(current!=NULL)    printk("get_console(int i=%d);",i);
    //    if ((derniere_console_utilisee->numero)==i) return derniere_console_utilisee;
    if (i==0) return Console;
    c=c->suiv;
    while ((c->numero)!=0)
    {
        if ((c->numero)==i) return c;
        c=c->suiv;
    }
    return NULL;
}


int del_console(int i)
{
    console * c;
    unsigned long flags;
    if (i==0) return -1;
    flags = irq_disable();
    c=get_console(i);
    if (c==0) {
        irq_restore(flags);
        return -1;
    }
    (c->prev->suiv)=c->suiv;
    (c->suiv->prev)=c->prev;
    if (derniere_console_utilisee==c) derniere_console_utilisee = c->suiv;
    if (current_console == i) {
        current_console = 0;
        flush_console(Console);
    }
    irq_restore(flags);
    kfree(c->video);
    kfree(c->couleur);
    destroy_file(c->clavier);
    kfree(c);
    return 0;
}

int clear_console(int i)
{
    console * c;
    int j;
    char coul;
    unsigned long flags = irq_disable();
    c=get_console(i);
    if (c==0) {
        irq_restore(flags);
        return -1;
    }
    coul=c->current_couleur;
    derniere_console_utilisee = c;
    for(j=0;j<2000;j++)
    {
        c->video[j]=' ';
        c->couleur[j] = coul;
    }
    c->x=1;
    c->y=1;
    if (c->numero==get_current_console()) flush_console(c);
    irq_restore(flags);
    return 0;
}

int get_console_xy(int i,int *x,int *y)
{
    console * c;
    c=get_console(i);
    if (c==0) return -1;
    derniere_console_utilisee = c;
    *x=c->x;*y=c->y;
    return 0;
}



int set_console_xy(int i,int x,int y)
{
    console * c;
    unsigned long flags = irq_disable();
    c=get_console(i);
    if (c==0) {
        irq_restore(flags);
        return -1;
    }
    if (x < 1) x = 1;
    if (x > 80) x = 80;
    if (y < 1) y = 1;
    if (y > 25) y = 25;
    derniere_console_utilisee = c;
    c->x=x;
    c->y=y;
    irq_restore(flags);
    return 0;
}

void decale(console * c)
{
    int i;
    if (c->scroll==0)
        return;
    for(i=0;i<1920;i++)
    {
        c->video[i]=c->video[i+80];
        c->couleur[i]=c->couleur[i+80];
    }
    for(i=1920;i<2000;i++)
    {
        c->video[i]=' ';
        c->couleur[i]=c->current_couleur;
    }
    if (c->numero==get_current_console()) flush_console(c);
}

int flush_console(console * c)
{
    copy2video(c->video,c->couleur);
    cursorxy(c->x,c->y);
    return(0);
}

//extern char * video;

int _putchar(console * c, char ch,int j)
{
    int i;
    i=(c->y-1)*80+(c->x-1);
    if (i < 0 || i >= 2000) return -1;
    c->video[i]=ch;
    c->couleur[i]=c->current_couleur;
    if (j==get_current_console())
    {
        printxy(ch,c->x-1,c->y-1,c->current_couleur);
        cursorxy(c->x+1,c->y);
    }
    return 0;
}

int putchar(int i,char ch)
{
    console * c;
    unsigned long flags = irq_disable();
    c=get_console(i);
    if (c==0) {
        irq_restore(flags);
        return -1;
    }
    derniere_console_utilisee = c;

    if(c->wait!=0)
        switch(c->wait)
        {
            case 1:
                {
                    c->current_couleur=ch;
                    c->wait = 0;
                    irq_restore(flags);
                    return 1;
                }
            default:
                irq_restore(flags);
                return -1;
        }



    switch(ch)
    {
        case '\n':
            {
                if((c->y)<25) (c->y)++;
                else decale(c);
                c->x=1;
                if(i==current_console) cursorxy(c->x,c->y);
                irq_restore(flags);
                return 1;
            }
        case 127:
            {
                if ((c->x)>1) (c->x)--;
                _putchar(c,' ',i);
                if(i==current_console) cursorxy(c->x,c->y);
                irq_restore(flags);
                return 1;
            }
        case 27:
            {
                c->current_couleur=ch;
                c->wait = 1;
                irq_restore(flags);
                return 1;
            }

        default:
            {

                _putchar(c,ch,i);
                if((c->x)<80) (c->x)++;
                else
                {
                    if((c->y)<25) (c->y)++;
                    else decale(c);
                    c->x=1;
                    if(i==current_console) cursorxy(c->x,c->y);
                }

                irq_restore(flags);
                return 1;
            }
    }
    irq_restore(flags);
    return 0;
}

int text(int i,char* a)
{
    char * b;
    b=a;
    while(*b!=0)
    {
        if(putchar(i,*b)==-1) return -1;
        b+=1;
    }
    return 0;
}

ssize_t user_console_read(char * buffer,ssize_t nb,struct fichier * fich)
{
    int i;
    char c;
    int ival;
    console * cons = (console*) fich->data;
    super_cons=cons->numero;
    //    if(cons->numero==1) tprintk("entree read %x\n",fich);
    char * b;
    b=buffer;
    if (fich->block==1)
    {
        for(i=0;i<nb;i++)
        {
            /*
            //        printk("hello\n");
            c=getchar_clavier(cons->numero);
            while (c==-1)
            {
            //if(fich->owner->pid!=current->pid) panic("j'ai trouvé!!!\n");
            //printk("houlala : fich:%x process:%d %d\n",fich, fich->owner->pid, current->pid);
            cons->read_bloc = fich->owner;
            cons->bloc = 1;
            super_cons=cons->numero;
            if(__debug==1) printk("dodo process %d, je suis %d,%d,%x,%x\n",fich->owner->pid,current->pid,current->fichier[0]->owner->pid,fich,&fich);

            go_to_sleep(fich->timeout);
            if(__debug==1) printk("fin dodo, je suis %d\n",current->pid);
            //        cons->bloc = 0;
            c=getchar_clavier(cons->numero);
            if(__debug==1) printk("c=%d\n",c);
            }*/

            ival=(int) file_read(cons->clavier);
            //  printk("ival : %d\n",ival);
            c=(char) ival;
            get_user_cr3();
            *b=c;
            get_system_cr3();
            b+=1;
        }
        return nb;
    } else
    {
        for(i=0;i<nb;i++)
        {
            if(file_read_nobloc(cons->clavier,(void**) &ival)==0) return i;
            c = (char) ival;
            /*
               c=getchar_clavier(cons->numero);
               if (c==-1) return i;
               */
            get_user_cr3();
            *b=c;
            get_system_cr3();
            b+=1;
        }
        return nb;
    }
}

ssize_t user_console_write(const char* buffer,ssize_t nb,struct fichier * fich)
{
    const char * b;
    int i;
    char c;
    b=buffer;
    console * cons = (console*) fich->data;
    for(i=0;i<nb;i++)
    {
        get_user_cr3();
        c=*b;
        get_system_cr3();
        if(putchar(cons->numero,c)==-1) return i;
        b+=1;
    }
    return nb;
}

int user_console_ioctl(int call, void * param,struct fichier * fich)
{
    console * cons = (console*) fich->data;

    switch(call)
    {
        case NOECHO:
            cons->echo = 0;
            break;
        case ECHO:
            cons->echo = 1;
            break;
        case BLOCK:
            fich->block = 1;
            break;
        case NOBLOCK:
            fich->block = 0;
            break;
        case NOSCROLL :
            cons->scroll=0;
            break;
        case SCROLL :
            cons->scroll=1;
            break;
    }

    return 0;
}

int user_console_close(struct fichier * fich)
{
    (void) fich;
    return 0;
}

static char buf[512];

int printk(const char *fmt, ...)
{

    va_list args;
    int i;
    unsigned long flags = irq_disable();

    va_start(args, fmt);
    i = vsprintf(buf, fmt, args);
    va_end(args);

    text(get_current_console(),buf);
    irq_restore(flags);
    return i;
}

int tprintk(const char *fmt, ...)
{

    va_list args;
    int i;
    unsigned long flags = irq_disable();

    va_start(args, fmt);
    i = vsprintf(buf, fmt, args);
    va_end(args);

    text(super_cons,buf);
    irq_restore(flags);
    return i;
}

int printk_r(const char *fmt, ...)
{
    va_list args;
    int i;
    char lbuf[512];
    unsigned long flags = irq_disable();

    va_start(args, fmt);
    i = vsprintf(lbuf, fmt, args);
    va_end(args);

    text(get_current_console(),lbuf);
    irq_restore(flags);
    return i;
}


// This one is used for debug purpose, to have a printk event when the
// consoles are not configured
// This is useful for debugging the memory management or the start
// of the kernel, when bios is no longer accessible
static char early_buf[512];
static int early_printk_called = 0;

int early_printk (const char *fmt, ...)
{
    va_list args;
    int ret;

    va_start(args, fmt);
    ret = vsprintf(early_buf, fmt, args);
    va_end(args);

    if (early_printk_called == 0) {
    	early_console_init();
	early_printk_called = 1;
    }

    early_print (early_buf);
    return ret;
}


