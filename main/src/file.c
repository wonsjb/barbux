#include <file.h>
#include <stdio.h>

/* ma_file=creer_file() */ 
file creer_file()
{
    file f;
    f=(file *) kalloc(sizeof(struct _file));
    if (f==NULL) return NULL;
    f->deb=NULL;
    f->fin=NULL;
    return(f);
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
