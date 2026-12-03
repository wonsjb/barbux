/* $Id: file.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <file.h>
#include <stdio.h>
#include <kalloc.h>
#include <process.h>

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
    if(size>0) f->static_tab = kalloc(size * sizeof(void*));
    else f->static_tab = NULL;
    f->waiting=0;
    f->size=0;
    return(f);
}



int destroy_file(file f)
{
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
    mutex_lock(f->mutex);
    i=enfiler_unsafe(elt,f);
    mutex_unlock(f->mutex);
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
	f->size++;
    } else
    {
	if(f->size == f->size_max) return -1;
	if(f->static_fin == (f->size_max-1)) f->static_fin = 0;
	else if (f->size != 0 ) f->static_fin ++;
	f->static_tab[f->static_fin]=elt;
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
    mutex_lock(f->mutex);
    i=defiler_unsafe(f);
    mutex_unlock(f->mutex);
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
    } else
    {
	if (f->size == 0)
	{
	    return -1;
	}
	if(f->static_deb==(f->size_max-1)) f->static_deb = 0;
	else if (f->size!=1) f->static_deb++;
	f->size--;
    }
    return 0; 
}

void * file_read(file f)
{
    void * valeur;
    mutex_lock(f->mutex);
    current->fifo=f;
    if(!file_vide(f))
    {
	valeur = dernier(f);
	defiler_unsafe(f);
	current->fifo=NULL;
	mutex_unlock(f->mutex);
	return valeur;
    } else
    {
	f->waiting++;
	mutex_unlock(f->mutex);
	mutex_lock(f->queue);
	mutex_lock(f->mutex);
	valeur = dernier(f);
	f->waiting--;
	if(f->waiting==0 || (f->mode & ONE_READ) ) defiler_unsafe(f);
	current->fifo=NULL;
	mutex_unlock(f->mutex);
	return valeur;
    }
}

int file_remove(file f, struct process * p)
{
    int i;
    mutex_lock(f->mutex);
//    printk("file_remove entry\n");
	
    i=mutex_remove(f->queue,p);
    if(i==1) f->waiting--;
//    printk("file_remove sortie\n");
    mutex_unlock(f->mutex);
    return i;
}
    

int file_read_nobloc(file f,void ** res)
{
    void * valeur;
    mutex_lock(f->mutex);
    if(!file_vide(f))
    {
	valeur = f->fin->tete;
	defiler_unsafe(f);
	*res = valeur;
	mutex_unlock(f->mutex);
	return 1;
    } else
    {
	mutex_unlock(f->mutex);
	return 0;
    }
}

void file_write(file f,void * elt)
{
    if( f->mode & WRITE_NO_BLOC ) 
    {
	if(mutex_try_lock(f->mutex)==0) return;
    } else mutex_lock(f->mutex);
    enfiler_unsafe(elt,f);
    if(f->mode & ONE_READ) if (mutex_wait(f->queue)) mutex_unlock(f->queue);
    if(f->mode & ALL_READ) while (mutex_wait(f->queue)) mutex_unlock(f->queue);
    mutex_unlock(f->mutex);
}
