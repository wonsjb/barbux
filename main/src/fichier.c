#include <stdio.h>
#include <fichier.h>

int create_fichier(struct fichier ** dest)
{
    int i;
    for(i=0;i<NB_FICHIER;i++)
    {
	dest[i]=NULL;
    }

}

int detruire_fichier(struct fichier ** dest)
{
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

