/* $Id: mutex.c,v 1.4 2006/11/11 16:50:44 rmp91 Exp $ */

#include <stdio.h>
#include <process.h>
#include <mutex.h>
#include <kalloc.h>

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
    while(!file_vide_mutex(f))
    {
	proc = dernier_mutex(f);
	defiler_mutex(f,NULL);
	wake(proc->pid);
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
    if ((f->deb)==NULL)
    {
        (f->fin)=ptr;
        ptr->corps = NULL;
    }
    else
    {
        (f->deb->corps)=ptr;
    }

    (ptr->tete)=elt;
    (f->deb)=ptr;
    return 0;
}

int remove_mutex(struct process * elt,file_mutex f)
{
    filet_mutex *ptr;
    filet_mutex *ptr2;
    ptr = f->deb;
    if(ptr == NULL) return 0;
//    printk("passed 1\n");
    if(ptr == f->deb && ptr == f->fin)
    {
	f->deb = NULL;
	f->fin = NULL;
//	printk("c la!!!\n");
	kfree(ptr);
	return 1;
    }
    while(ptr!=f->fin)
    {
	if(ptr->tete == elt)
	{
	    if(ptr == f->deb && ptr == f->fin)
	    {
		f->deb = NULL;
		f->fin = NULL;
		kfree(ptr);
		return 1;
	    } 
	    if(ptr == f->deb)
	    {
		f->deb = ptr->corps;
		kfree(ptr);
		return 1;
	    }
	    ptr2->corps = ptr;
	    kfree(ptr);
	    return 1;
	}
	ptr2=ptr;
	ptr=ptr->corps;
    }
    if(ptr->tete == elt)
    {
	f->fin = ptr2;
	return 1;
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
	if (current == NULL)
	{
		*mutex=(mutex_t)kalloc_mutex(sizeof(struct mutex_struct));
		(*mutex)->state=m_state;
		(*mutex)->wait = creer_file_mutex();
		(*mutex)->mode = FREE_BY_LOCK;
	} else
	{
		int state = current->state;
		current->state=UNINTERRUPTIBLE;
		*mutex=(mutex_t)kalloc_mutex(sizeof(struct mutex_struct));
		//      printk("process %d: creation %x\n",current->pid,*mutex);
		(*mutex)->state=m_state;
		(*mutex)->wait = creer_file_mutex();
		(*mutex)->mode = FREE_BY_LOCK;
		current->state=state;

	}
	return 0;
}

int mutex_mode(mutex_t mutex,int mode)
{
    if (mode == 0) return mutex->mode;
    mutex->mode = mode;
    return 0;
}

int mutex_destroy(mutex_t mutex)
{
    int state;
    
    if (current==NULL) return 0;
    
    state=current->state;
    current->state=UNINTERRUPTIBLE;
    destroy_file_mutex(mutex->wait);
    kfree_mutex(mutex);
    current->state=state;
    return 0;
    
}

int mutex_lock(mutex_t mutex)
{
    int state;
   
    if (current==NULL) return 0;
    
    state=current->state;
    current->state=UNINTERRUPTIBLE;
    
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
    	    void * mem;
    	    go_to_sleep_value(0,&mem);
    	    kfree(mem);
    	}
    }
    current->state=state;
    return 0;
	
}

int mutex_remove(mutex_t mutex,struct process * p)
{
    int i, state;
    state=current->state;
    current->state=UNINTERRUPTIBLE;

    i=remove_mutex(p,mutex->wait);

    current->state=state;
    return i;
}

int mutex_try_lock(mutex_t mutex)
{
    int state;

    if (current==NULL) return 0;
    state=current->state;
    current->state=UNINTERRUPTIBLE;
    if(mutex->state==UNLOCKED)
    {
	mutex->state=LOCKED;
	current->state=state;
	return 1;
    } else 
    {
	current->state=state;
	return 0;
    }
}

int mutex_unlock(mutex_t mutex)
{
    int state;
    struct process * proc;
    
    if (current==NULL) return 0;
    
    
    state = current->state;
    current->state=UNINTERRUPTIBLE;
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
    current->state=state;
    return 0;
}

int mutex_wait(mutex_t mutex)
{
    return (!file_vide_mutex(mutex->wait));
}
