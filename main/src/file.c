#include <file.h>
#include <stdio.h>

/* ma_file=creer_file() */ 
file creer_file()
{
    file f;
    f=(file *) kalloc(sizeof(struct _file));
    if (f==NULL) return NULL;
    mutex_init(&(f->mutex),UNLOCKED);
    mutex_init(&(f->queue),LOCKED);
    f->deb=NULL;
    f->fin=NULL;
    return(f);
}

int destroy_file(file f)
{
    while(!file_vide(f))
    {
	defiler_unsafe(f);
    }
    mutex_destroy(f->mutex);
    mutex_destroy(f->queue);
    kfree(f);
    return 0;
}
    

/*file_vide(mafile) */
int file_vide(file f)
{
    return((f->deb)==NULL);
}

/* enfiler(mon_element_source,mafile) */
int enfiler(void * elt,file f)
{
    filet *ptr;
    mutex_lock(f->mutex);
    ptr=(filet *) kalloc(sizeof(filet));
    if (ptr == NULL)
    {
	mutex_unlock(f->mutex);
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
    mutex_unlock(f->mutex);
    return 0;
}

int enfiler_unsafe(void * elt,file f)
{
    filet *ptr;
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
    return 0;
}
/* mon_element_destination=dernier (ma_file) */
void * dernier(file f)
{
    return(f->fin->tete);
}

/* defiler (ma_file) */
int defiler(file f)
{
    filet *ptr;
    if (f->deb == NULL)
    {
	return -1;
    }
    mutex_lock(f->mutex);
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
    mutex_unlock(f->mutex);
    return 0;
}


int defiler_unsafe(file f)
{
    filet *ptr;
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
    return 0;
}

void * file_read(file f)
{
    void * valeur;
    mutex_lock(f->mutex);
    if(!file_vide(f))
    {
	valeur = f->fin->tete;
	defiler_unsafe(f);
	mutex_unlock(f->mutex);
	return valeur;
    } else
    {
	mutex_unlock(f->mutex);
	mutex_lock(f->queue);
	mutex_lock(f->mutex);
	valeur = f->fin->tete;
	defiler_unsafe(f);
	mutex_unlock(f->mutex);
	return valeur;
    }
}

void file_write(file f,void * elt)
{
    mutex_lock(f->mutex);
    enfiler_unsafe(elt,f);
    if (mutex_wait(f->queue)) mutex_unlock(f->queue);
    mutex_unlock(f->mutex);
}
