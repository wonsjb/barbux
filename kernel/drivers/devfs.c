/* $Id: devfs.c,v 1.5 2006/11/12 11:34:06 barbux Exp $ */

#include <devfs.h>
#include <vfs.h>
#include <list.h>
#include <kalloc.h>
#include <string.h>
#include <stdio.h>
#include <erreur.h>
#include <fichier.h>
#include <string.h>
#include <console.h>
#include <process.h>
#include <char.h>
#include <block.h>
#include <fs.h>
#include <features.h>

typedef enum
{
    char_dev_e,
    block_dev_e
} device_type_t;

struct devfs_file
{
    char * name;
    union
    {
        struct char_dev * char_device;
        struct block_dev * block_device;
    } device;
    device_type_t device_type;

    int count;

    struct devfs_file * next;
};


static struct devfs_file * devfs_root;

static struct heure hp = {19,30,0};
static struct date dp = {19,2,1981};


static struct devfs_file * get_from_name(const char * name)
{
    struct devfs_file * tmp = devfs_root;

    while(tmp!=NULL)
    {
        if(!strcmp(name,tmp->name)) return tmp;
        tmp=tmp->next;
    }
    return NULL;
}

struct char_dev * devfs_get_char(const char * name)
{
    struct devfs_file * aFile = get_from_name(name);
    if (!aFile) return NULL;
    if (aFile->device_type != char_dev_e) return NULL;
    return aFile->device.char_device;
}

struct block_dev * devfs_get_block(const char * name)
{
    struct devfs_file * aFile = get_from_name(name);
    if (!aFile) return NULL;
    if (aFile->device_type != block_dev_e) return NULL;
    return aFile->device.block_device;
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



int devfs_register_char(const char * name, struct char_dev * device)
{
    struct devfs_file * newdev;
    //    printk("Devfs register : %s\n",name);
    newdev = (struct devfs_file *) kalloc(sizeof(struct devfs_file));
    newdev->name = kalloc(strlen(name)+1);

    //    printk("devfs_register %s %d\n",name,param);

    strcpy(newdev->name,name);

    newdev->device.char_device = device;
    newdev->device_type = char_dev_e;

    newdev->count = 0;

    newdev->next=devfs_root;
    devfs_root=newdev;

    //    ADD_TO_LIST(devfs_root,newdev);

    return 0;
}


int devfs_register_block(const char * name, struct block_dev * device)
{
    struct devfs_file * newdev;
    printk("Devfs register : %s\n",name);
    newdev = (struct devfs_file *) kalloc(sizeof(struct devfs_file));
    newdev->name = kalloc(strlen(name)+1);

    //    printk("devfs_register %s %d\n",name,param);

    strcpy(newdev->name,name);

    newdev->device.block_device = device;
    newdev->device_type = block_dev_e;

    newdev->count = 0;

    newdev->next=devfs_root;
    devfs_root=newdev;

    //    ADD_TO_LIST(devfs_root,newdev);

    return 0;
}


int devfs_unregister(const char * name)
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


ssize_t devfs_read(char * dest,ssize_t nb,struct fichier * fich)
{
    int i=0;
    struct vfs_fichier send;
    struct devfs_file * rep;

    //    printk("vfs_generic_read : %x %d\n",dest,nb);

    while (nb>=sizeof(struct vfs_fichier))
    {
        rep = getbyint(devfs_root,fich->pos);
        if (rep==NULL) return i;
        strncpy(send.nom, rep->name, sizeof(send.nom) - 1);
        send.nom[sizeof(send.nom) - 1] = '\0';
        send.taille = 0;
        send.heuremodif=hp ;
        send.datemodif=dp ;
        send.dernieraccess=dp ;
        send.heurecreation=hp ;
        send.datecreation=dp ;

        set_cr3(mm_get_phys_cr3(fich->owner->space));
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
    return 0;
}

int devfs_open(struct fichier * fich,const char * name,int type,struct vfs_rep * vfs)
{
    struct devfs_file * tmp;
    //    printk("devfs open test: ___ %s ___\n",name);

    while (*name == '/') name++;

    if(strlen(name)==0)
    {

        // ouverture du repertoire pour un ls


        fich->pos = 0;
        fich->read = devfs_read;
        fich->close = devfs_close;
        fich->write = NULL;
        fich->ioctl = NULL;

        return 0;
    }

    tmp = get_from_name(name);

    if(tmp==NULL) return -ENOFILE;

    struct char_dev * a_char_dev;
    struct block_dev * a_block_dev;

    switch (tmp->device_type)
    {
    case char_dev_e:
        a_char_dev = tmp->device.char_device;
        return a_char_dev->open(fich, type, a_char_dev);
    case block_dev_e:
        a_block_dev = tmp->device.block_device;
        return a_block_dev->devfs_open(fich, type, a_block_dev);
    default:
        // should not happen
        return -ENOFILE;
    }

}

int devfs_unlink(const char * name,struct vfs_rep * vfs)
{
    return devfs_unregister(name);
}

int devfs_umount(struct vfs_rep * vfs)
{
    //TODO tout cleaner

    return 0;
}

static int devfs_mount (struct vfs_rep * racine, struct block_dev * dev,struct fs_driver* driver)
{
    racine->open = devfs_open;
    racine->unlink = devfs_unlink;
    racine->umount = devfs_umount;

    return 0;
}

static int devfs_init(struct fs_driver* driver)
{
    INIT_LIST(devfs_root);
    return 0;
}


struct fs_driver devfs_fs __driver_fs =
{
    .name = "devfs",
    .mount = devfs_mount,
    .init = devfs_init,
    .next = 0
};


