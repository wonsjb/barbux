#include <stdio.h>
#include <process.h>
#include <fichier.h>

int user_console_read(void * buffer,int nb,struct fichier * fich);
int user_console_write(void * buffer,int nb,struct fichier * fich);
int user_console_ioctl(int call,void * param,struct fichier * fich);

int create_fichier(struct fichier ** dest,struct process * proc)
{
    int i;
    struct fichier * fich;
    for(i=0;i<NB_FICHIER;i++)
    {
	dest[i]=NULL;
    }
    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    fich->write = NULL;
    fich->close = NULL;
    fich->block = 1;
    fich->timeout = 0;
    fich->read = user_console_read;
    fich->ioctl = user_console_ioctl;
    fich->nb = 0;
    fich->data = get_console(proc->console); 
   
    fich->owner = proc;
    
    dest[0] = fich;

    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    fich->close = NULL;
    fich->read = NULL;
    fich->write = user_console_write;
    fich->ioctl = user_console_ioctl;
    fich->nb = 1;
    fich->data = get_console(proc->console); 
    fich->owner = proc;

    dest[1] = fich;
 
    fich = (struct fichier *) kalloc(sizeof(struct fichier));
    fich->close = NULL;
    fich->read = NULL;
    fich->write = user_console_write;
    fich->ioctl = user_console_ioctl;
    fich->nb = 2;
    fich->data = get_console(proc->console); 
    fich->owner = proc;

    dest[2] = fich;
    

   

}

int detruire_fichier(struct fichier ** dest)
{
    int i;
    for(i=0;i<NB_FICHIER;i++)
    {
	if (dest[i]!=NULL)
	{
	    if(dest[i]->close!=NULL)dest[i]->close(dest[i]);
	    kfree(dest[i]);
	}
    }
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

