/* $Id: fichier.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <stdio.h>
#include <process.h>
#include <fichier.h>
#include <kalloc.h>
#include <console.h>
#include <string.h>

int create_fichier(struct process * proc)
{
    int i;
    struct fichier * fich;
    struct fichier ** dest;
    proc->fichier=kalloc(NB_FICHIER * sizeof(struct fichier *));
    if (proc->fichier == NULL) return -1;
    dest=proc->fichier;
    for(i=0;i<NB_FICHIER;i++)
    {
	dest[i]=NULL;
    }
    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    if (fich == NULL) {
	kfree(dest);
	proc->fichier = NULL;
	return -1;
    }
    memset(fich, 0, sizeof(struct fichier));
    fich->write = NULL;
    fich->close = user_console_close;
    fich->block = 1;
    fich->timeout = 0;
    fich->read = user_console_read;
    fich->ioctl = user_console_ioctl;
    fich->nb = 0;
    fich->data = get_console(proc->console); 
   
    fich->owner = proc;
    
    dest[0] = fich;

    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    if (fich == NULL) {
	detruire_fichier(proc);
	return -1;
    }
    memset(fich, 0, sizeof(struct fichier));
    fich->close = user_console_close;
    fich->read = NULL;
    fich->write = user_console_write;
    fich->ioctl = user_console_ioctl;
    fich->nb = 1;
    fich->data = get_console(proc->console); 
    fich->owner = proc;

    dest[1] = fich;
 
    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    if (fich == NULL) {
	detruire_fichier(proc);
	return -1;
    }
    memset(fich, 0, sizeof(struct fichier));
    fich->close = user_console_close;
    fich->read = NULL;
    fich->write = user_console_write;
    fich->ioctl = user_console_ioctl;
    fich->nb = 2;
    fich->data = get_console(proc->console); 
    fich->owner = proc;

    dest[2] = fich;
 
    return 0;  
}

int detruire_fichier(struct process * proc)
{
    int i;
    struct fichier ** dest = proc->fichier;
    if(dest == NULL) return 0;
    for(i=0;i<NB_FICHIER;i++)
    {
	if (dest[i]!=NULL)
	{
	    if(dest[i]->close!=NULL) dest[i]->close(dest[i]);
	    if(dest[i]!=NULL) {
		kfree(dest[i]);
		dest[i] = NULL;
	    }
	}
    }
    kfree(dest);
    proc->fichier = NULL;
    return 0;
    
}

int get_first_libre(struct fichier ** dest)
{
    int i;
    for(i=0;i<NB_FICHIER;i++)
    {
   //     printk("valeur %d %x\n",i,dest[i]);
	if(dest[i]==NULL) return i;
    }
    return -1;
}

struct fichier * get_file_descriptor(struct process * p)
{
    int i = get_first_libre(p->fichier);
    if(i<0) return NULL;
    p->fichier[i]=kalloc(sizeof(struct fichier));
    if (p->fichier[i] == NULL) return NULL;
    memset(p->fichier[i], 0, sizeof(struct fichier));
    p->fichier[i]->nb=i;
    p->fichier[i]->owner = p;
    return p->fichier[i];
}

int free_file_descriptor(struct fichier * p)
{
    struct fichier ** pp;
//    int i;
    pp = &(p->owner->fichier[p->nb]);
    kfree(p);
    *pp=NULL;
    return 0;
}
