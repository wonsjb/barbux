/* $Id: mutex.c,v 1.4 2006/11/11 16:50:44 rmp91 Exp $ */

#include <stdio.h>
#include <process.h>
#include <mutex.h>
#include <kalloc.h>
#include <interrupt.h>

int file_vide_mutex(file_mutex f);
struct process * dernier_mutex(file_mutex f);
int defiler_mutex(file_mutex f,mutex_t mutex);

file_mutex creer_file_mutex()
{
    file_mutex f;
    f=(file_mutex) kalloc_mutex(sizeof(struct _file_mutex));
    if (f==NULL) return NULL;
    f->deb=NULL;
    f->fin=NULL;
    return(f);
}

int destroy_file_mutex(file_mutex f)
{
    struct process * proc;
    if (f == NULL) return 0;
    while(!file_vide_mutex(f))
    {
	proc = dernier_mutex(f);
	defiler_mutex(f,NULL);
	wake_up_value(proc, NULL);
    }
    kfree_mutex(f);
    return 0;
}
	

/*file_vide(mafile) */
int file_vide_mutex(file_mutex f)
{
    return((f->deb)==NULL);
}

/* enfiler(mon_element_source,mafile) */
int enfiler_mutex(struct process * elt,file_mutex f)
{
    filet_mutex *ptr;
    ptr=(filet_mutex *) kalloc_mutex(sizeof(filet_mutex));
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
    return 0;
}

int remove_mutex(struct process * elt,file_mutex f)
{
    filet_mutex *ptr;
    filet_mutex *prev = NULL;

    if (f == NULL) return 0;
    ptr = f->fin;
    while (ptr != NULL)
    {
	if (ptr->tete == elt)
	{
	    if (prev == NULL)
		f->fin = ptr->corps;
	    else
		prev->corps = ptr->corps;

	    if (ptr == f->deb)
		f->deb = prev;

	    kfree_mutex(ptr);
	    return 1;
	}
	prev = ptr;
	ptr = ptr->corps;
    }
    return 0;
}

/* mon_element_destination=dernier (ma_file) */
struct process * dernier_mutex(file_mutex f)
{
    return(f->fin->tete);
}

/* defiler (ma_file) */
int defiler_mutex(file_mutex f,mutex_t mutex)
{
    filet_mutex *ptr;
    if (f->deb == NULL)
    {
        return -1;
    }
    if ((f->deb)==(f->fin))
    {
	if(mutex == NULL) kfree_mutex(f->deb);
	else if(mutex->mode == FREE_BY_UNLOCK) kfree_mutex(f->deb);
	else if(mutex->mode == FREE_BY_LOCK) mutex->free = f->deb;
        f->deb=NULL;
        f->fin=NULL;
    }
    else
    {
        ptr=(f->fin);
        (f->fin)=(f->fin->corps);
	if(mutex == NULL) kfree_mutex(ptr);
	else if(mutex->mode == FREE_BY_UNLOCK) kfree_mutex(ptr);
	else if(mutex->mode == FREE_BY_LOCK) mutex->free = ptr;
    }
    return 0;
}


int mutex_init(mutex_t * mutex,int m_state)
{
	unsigned long flags;
	if (mutex == NULL) return -1;
	flags = irq_disable();
	*mutex=(mutex_t)kalloc_mutex(sizeof(struct mutex_struct));
	if (*mutex == NULL) {
		irq_restore(flags);
		return -1;
	}
	(*mutex)->state=m_state;
	(*mutex)->wait = creer_file_mutex();
	(*mutex)->mode = FREE_BY_LOCK;
	(*mutex)->free = NULL;
	irq_restore(flags);
	return 0;
}

int mutex_mode(mutex_t mutex,int mode)
{
    if (mutex == NULL) return -1;
    if (mode == 0) return mutex->mode;
    mutex->mode = mode;
    return 0;
}

int mutex_destroy(mutex_t mutex)
{
    unsigned long flags;
    
    if (mutex == NULL) return 0;
    
    flags = irq_disable();
    destroy_file_mutex(mutex->wait);
    kfree_mutex(mutex);
    irq_restore(flags);
    return 0;
    
}

int mutex_lock(mutex_t mutex)
{
    unsigned long flags;
   
    if (current==NULL || mutex==NULL) return 0;
    
    flags = irq_disable();
    
//   printk("process %d: lock %x state %d\n",current->pid,mutex,mutex->state);
    
    if(mutex->state==UNLOCKED)
    {
    	mutex->state=LOCKED;
    }
    else
    {
    	enfiler_mutex(current,mutex->wait);
    	if(mutex->mode==FREE_BY_UNLOCK) go_to_sleep(0);
    	else if (mutex->mode==FREE_BY_LOCK)
    	{
    	    void * mem = NULL;
    	    current->value = NULL;
    	    go_to_sleep_value(0,&mem);
    	    if (mem != NULL)
    		kfree_mutex(mem);
    	}
    }
    irq_restore(flags);
    return 0;
	
}

int mutex_remove(mutex_t mutex,struct process * p)
{
    int i;
    unsigned long flags;
    if (mutex == NULL) return 0;
    flags = irq_disable();

    i=remove_mutex(p,mutex->wait);

    irq_restore(flags);
    return i;
}

int mutex_try_lock(mutex_t mutex)
{
    unsigned long flags;

    if (current==NULL || mutex==NULL) return 0;
    flags = irq_disable();
    if(mutex->state==UNLOCKED)
    {
	mutex->state=LOCKED;
	irq_restore(flags);
	return 1;
    } else 
    {
	irq_restore(flags);
	return 0;
    }
}

int mutex_unlock(mutex_t mutex)
{
    unsigned long flags;
    struct process * proc;
    
    if (current==NULL || mutex==NULL) return 0;
    
    flags = irq_disable();
//    printk("process %d: unlock %x state %d\n",current->pid,mutex,mutex->state);
    
    if(mutex->state==UNLOCKED)
    {
    } else
    {
	if(file_vide_mutex(mutex->wait))
	{
	    mutex->state=UNLOCKED;
	} else
	{
	    proc = dernier_mutex(mutex->wait);
	    defiler_mutex(mutex->wait,mutex);
	    if(mutex->mode == FREE_BY_UNLOCK) wake_up(proc);
	    else if (mutex->mode == FREE_BY_LOCK) wake_up_value(proc,mutex->free);
	}
    }
    irq_restore(flags);
    return 0;
}

int mutex_wait(mutex_t mutex)
{
    unsigned long flags;
    int waiting;
    if (mutex == NULL) return 0;
    flags = irq_disable();
    waiting = (!file_vide_mutex(mutex->wait));
    irq_restore(flags);
    return waiting;
}
