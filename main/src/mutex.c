#include <stdio.h>
#include <process.h>
#include <mutex.h>

/* ma_file=creer_file() */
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
	defiler_mutex(f);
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
/* mon_element_destination=dernier (ma_file) */
struct process * dernier_mutex(file_mutex f)
{
    return(f->fin->tete);
}

/* defiler (ma_file) */
int defiler_mutex(file_mutex f)
{
    filet_mutex *ptr;
    if (f->deb == NULL)
    {
        return -1;
    }
    if ((f->deb)==(f->fin))
    {
        kfree_mutex(f->deb);
        f->deb=NULL;
        f->fin=NULL;
    }
    else
    {
        ptr=(f->fin);
        (f->fin)=(f->fin->corps);
        kfree_mutex(ptr);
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
    } else
    {
	int state = current->state;
	current->state=UNINTERRUPTIBLE;
	*mutex=(mutex_t)kalloc_mutex(sizeof(struct mutex_struct));
  //      printk("process %d: creation %x\n",current->pid,*mutex);
	(*mutex)->state=m_state;
	(*mutex)->wait = creer_file_mutex();
	current->state=state;
    }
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
    
//    printk("process %d: lock %x state %d\n",current->pid,mutex,mutex->state);
    
    if(mutex->state==UNLOCKED)
    {
	mutex->state=LOCKED;
    } else
    {
	enfiler_mutex(current,mutex->wait);
	go_to_sleep(0);
    }
    current->state=state;
    return 0;
	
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
	    defiler_mutex(mutex->wait);
	    wake(proc->pid);
	}
    }
    current->state=state;
    return 0;
}

int mutex_wait(mutex_t mutex)
{
    return (!file_vide_mutex(mutex->wait));
}
