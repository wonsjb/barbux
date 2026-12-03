/* $Id: file.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <file.h>
#include <stdio.h>
#include <kalloc.h>
#include <process.h>
#include <interrupt.h>

int enfiler_unsafe(void * elt,file f);
int defiler_unsafe(file f);


/* ma_file=creer_file(ONE_READ,0) */ 
file creer_file(int mode,int size)
{
    file f;
    f=(file) kalloc(sizeof(struct _file));
    if (f==NULL) return NULL;
    mutex_init(&(f->mutex),UNLOCKED);
    mutex_init(&(f->queue),LOCKED);
    f->deb=NULL;
    f->fin=NULL;
    f->mode = mode;
    f->static_deb=0;
    f->static_fin=0;
    if(size>0) f->mode |= STATIC_FILE;
    f->size_max = size;
    if(size>0) {
        f->static_tab = kalloc(size * sizeof(void*));
        if (f->static_tab == NULL) {
            mutex_destroy(f->mutex);
            mutex_destroy(f->queue);
            kfree(f);
            return NULL;
        }
    }
    else f->static_tab = NULL;
    f->waiting=0;
    f->size=0;
    return(f);
}



int destroy_file(file f)
{
    unsigned long flags;
    if (f == NULL) return 0;
    flags = irq_disable();
    if((f->mode & STATIC_FILE)==0)
    {
	while(!file_vide(f))
	{
	    defiler_unsafe(f);
	}
    } else
    {
	kfree(f->static_tab);
    }
    mutex_destroy(f->mutex);
    mutex_destroy(f->queue);
    kfree(f);
    irq_restore(flags);
    return 0;
}
    

/*file_vide(mafile) */
int file_vide(file f)
{
    if((f->mode & STATIC_FILE)==0)
    {
	return((f->deb)==NULL);
    } else
    {
	return (f->size==0);
    }
}

/* enfiler(mon_element_source,mafile) */
int enfiler(void * elt,file f)
{
    int i;
    unsigned long flags = irq_disable();
    i=enfiler_unsafe(elt,f);
    irq_restore(flags);
    return i;
}

int enfiler_unsafe(void * elt,file f)
{
    filet *ptr;
	
    if((f->mode & STATIC_FILE)==0)
    {
	ptr=(filet *) kalloc(sizeof(filet));
        if (ptr == NULL)
	{
	    return -1;
	}
	ptr->tete = elt;
	ptr->corps = NULL;
        if ((f->deb)==NULL) 
	{
	    (f->fin)=ptr;
	} 
	else 
	{
	    (f->deb->corps)=ptr;
	}
    
	(f->deb)=ptr;
	f->size++;
    } else
    {
	if(f->size == f->size_max) return -1;
	f->static_tab[f->static_fin]=elt;
	f->static_fin = (f->static_fin + 1) % f->size_max;
	f->size++;
    }	
    return 0;
}

/* mon_element_destination=dernier (ma_file) */
void * dernier(file f)
{
    if((f->mode & STATIC_FILE)==0)
    {
	return(f->fin->tete);
    } else
    {
	return f->static_tab[f->static_deb];
    }
}

/* defiler (ma_file) */
int defiler(file f)
{
    int i;
    unsigned long flags = irq_disable();
    i=defiler_unsafe(f);
    irq_restore(flags);
    return i;
}


int defiler_unsafe(file f)
{
    filet *ptr;
    if((f->mode & STATIC_FILE)==0)
    {
	if (f->deb == NULL)
        {
            return -1;
        }
        if ((f->deb)==(f->fin))
        {
            kfree(f->deb);
            f->deb=NULL;
            f->fin=NULL;
        }
        else 
        {
            ptr=(f->fin);
            (f->fin)=(f->fin->corps);
            kfree(ptr);
        }
        if (f->size > 0) f->size--;
    } else
    {
	if (f->size == 0)
	{
	    return -1;
	}
	f->static_deb = (f->static_deb + 1) % f->size_max;
	f->size--;
    }
    return 0; 
}

void * file_read(file f)
{
    void * valeur;
    unsigned long flags = irq_disable();
    current->fifo=f;
    while(file_vide(f))
    {
	f->waiting++;
	mutex_lock(f->queue);
	f->waiting--;
	if (!file_vide(f))
	{
	    valeur = dernier(f);
	    if(f->waiting==0 || (f->mode & ONE_READ) ) defiler_unsafe(f);
	    current->fifo=NULL;
	    irq_restore(flags);
	    return valeur;
	}
    }
    valeur = dernier(f);
    defiler_unsafe(f);
    current->fifo=NULL;
    irq_restore(flags);
    return valeur;
}

int file_remove(file f, struct process * p)
{
    int i;
    unsigned long flags = irq_disable();
//    printk("file_remove entry\n");
	
    i=mutex_remove(f->queue,p);
    if(i==1 && f->waiting > 0) f->waiting--;
//    printk("file_remove sortie\n");
    irq_restore(flags);
    return i;
}
    

int file_read_nobloc(file f,void ** res)
{
    void * valeur;
    unsigned long flags = irq_disable();
    if(!file_vide(f))
    {
	valeur = dernier(f);
	defiler_unsafe(f);
	*res = valeur;
	irq_restore(flags);
	return 1;
    } else
    {
	irq_restore(flags);
	return 0;
    }
}

void file_write(file f,void * elt)
{
    unsigned long flags = irq_disable();
    if (enfiler_unsafe(elt,f) == 0)
    {
	if(f->mode & ONE_READ) {
	    if (mutex_wait(f->queue)) mutex_unlock(f->queue);
	}
	if(f->mode & ALL_READ) {
	    while (mutex_wait(f->queue)) mutex_unlock(f->queue);
	}
    }
    irq_restore(flags);
}
