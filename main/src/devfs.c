#include <devfs.h>
#include <vfs.h>
#include <list.h>
#include <kalloc.h>
#include <string.h>
#include <stdio.h>
#include <erreur.h>
#include <fichier.h>
#include <string.h>

static struct devfs_file * devfs_root;

static struct heure hp = {19,30,0};
static struct date dp = {19,2,1981};


static struct devfs_file * get_from_name(char * name)
{
    struct devfs_file * tmp = devfs_root;

    while(tmp!=NULL)
    {
	if(!strcmp(name,tmp->name)) return tmp;
	tmp=tmp->next;
    }
    return NULL;
}
    
static struct devfs_file * getbyint(struct devfs_file * racine,int n)
{
    struct devfs_file * tmp=racine;
    while(n>0)
    {
        if(tmp==NULL) return NULL;
        tmp=tmp->next;
        n--;
    }
    return tmp;
}



int devfs_register(char * name, int (*open)(int param,struct process * p,int type) ,int param)
{
    struct devfs_file * newdev;
    newdev = (struct devfs_file *) kalloc(sizeof(struct devfs_file));
    newdev->name = kalloc(strlen(name)+1);

//    printk("devfs_register %s %d\n",name,param);
    
    strcpy(newdev->name,name);
    
    newdev->open = open;
    newdev->param = param;

    newdev->count = 0;

    newdev->next=devfs_root;
    devfs_root=newdev;
    
//    ADD_TO_LIST(devfs_root,newdev);

    /* FIXME: unused return value */
    return 0;
}

int devfs_unregister(char * name)
{
    struct devfs_file * tmp;
    struct devfs_file * tmp2;
    struct devfs_file * tmp3;

    int ret=0;
    
    tmp = get_from_name(name);
    if(tmp==NULL) return -ENOFILE;
    if(tmp->count!=0) return -EBUSY;
    
    REMOVE_FROM_LIST(devfs_root,tmp,tmp2,tmp3,ret);

    kfree(tmp->name);
    kfree(tmp);

    return ret;

}


int devfs_read(char * dest,int nb,struct fichier * fich)
{
    int i=0;
    struct vfs_fichier send;
    struct devfs_file * rep;
    
//    printk("vfs_generic_read : %x %d\n",dest,nb);
    
    while (nb>=sizeof(struct vfs_fichier))
    {
        rep = getbyint(devfs_root,fich->pos);
        if (rep==NULL) return i;
        strcpy(send.nom,rep->name);
        send.taille = 0;
        send.heuremodif=hp ;
        send.datemodif=dp ;
        send.dernieraccess=dp ;
        send.heurecreation=hp ;
        send.datecreation=dp ;

        get_cr3(fich->owner->context->cr3);
        memcpy(dest+i,&send,sizeof(struct vfs_fichier));
        get_system_cr3();

        fich->pos++;
        i+=sizeof(struct vfs_fichier);
        nb-=sizeof(struct vfs_fichier);
    }
    return i;

}

int devfs_close(struct fichier * fich)
{
    /* FIXME: unused return value */
    return 0;
}

int devfs_open(struct process * p,char * name,int type,struct vfs_rep * vfs)
{
    struct devfs_file * tmp;
//    printk("devfs open test: ___ %s ___\n",name);

    while (*name == '/') name++;

    if(strlen(name)==0)
    {

	// ouverture du repertoire pour un ls
	
	int i;

	i=get_first_libre(p->fichier);
	if(i==-1) return -6;

	p->fichier[i]=(struct fichier*)kalloc(sizeof(struct fichier));
	p->fichier[i]->nb=i;

//	p->fichier[i]->data = devfs_root;

	p->fichier[i]->pos = 0;
	p->fichier[i]->read = devfs_read;
	p->fichier[i]->close = devfs_close;
	p->fichier[i]->write = NULL;
	p->fichier[i]->ioctl = NULL;

	p->fichier[i]->owner = p;
		
	return i;
    }
    
    tmp = get_from_name(name);
    
    if(tmp==NULL) return -ENOFILE;
    
    return tmp->open(tmp->param,p,type);
    
}

int devfs_kill(struct process * p,char * name,struct vfs_rep * vfs)
{
    return devfs_unregister(name);
}

int devfs_umount(struct vfs_rep * vfs)
{
    //TODO tout cleaner

    /* FIXME: unused return value */
    return 0;
}


int devfs_mount(struct vfs_rep * vfs)
{
    INIT_LIST(devfs_root);
    vfs->open = devfs_open;
    vfs->kill = devfs_kill;
    vfs->umount = devfs_umount;

    /* FIXME: unused return value */
    return 0;
}


