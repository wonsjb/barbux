#include <devfs.h>
#include <vfs.h>
#include <list.h>
#include <kalloc.h>
#include <string.h>
#include <stdio.h>
#include <erreur.h>
#include <fichier.h>

static struct devfs_file * devfs_root;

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
    

int devfs_register(char * name, int (*open)(int param),int param)
{
    struct devfs_file * newdev;
    newdev = (struct devfs_file *) kalloc(sizeof(struct devfs_file));
    newdev->name = kalloc(strlen(name)+1);

    strcpy(newdev->name,name);
    
    newdev->open = open;
    newdev->param = param;

    newdev->count = 0;
    
    ADD_TO_LIST(devfs_root,newdev);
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


int devfs_open(struct process * p,char * name,int type,struct vfs_rep * vfs)
{
//    printk("devfs test: ___ %s ___\n",name);
    struct devfs_file * tmp;

    while (*name == '/') name++;

    if(strlen(name)==0)
    {

	// ouverture du repertoire pour un ls
	
	int i;

	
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

}


int devfs_mount(struct vfs_rep * vfs)
{
    INIT_LIST(devfs_root);
    vfs->open = devfs_open;
    vfs->kill = devfs_kill;
    vfs->umount = devfs_umount;
}


