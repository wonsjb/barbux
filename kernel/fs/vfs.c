/* $Id: vfs.c,v 1.5 2006/11/12 11:34:06 barbux Exp $ */

/************************************************
 * Barbux Virtual File System implantation
 *
 *
 *
 ***********************************************/

#include <barbux.h>
#include <stdio.h>
#include <erreur.h>
#include <fs.h>
#include <vfs.h>
#include <process.h>
#include <fichier.h>
#include <kalloc.h>
#include <string.h>
#include <features.h>
#include <panic.h>

static struct heure hp = {19,30,0};
static struct date dp = {19,2,1981};

struct vfs_rep * root;
struct vfs_rep * vfs_get_rep_null(const char * file,struct vfs_rep * racine);
static struct vfs_rep * getbyint(struct vfs_rep * racine,int n);

int vfs_generic_close(struct fichier * fich)
{
    /*
     * XXX: do_close() already do the free!
     int i = fich->nb;
     struct process * own = fich->owner;

     kfree(fich);
     own->fichier[i]=NULL;
     */
    return 0;
}

ssize_t vfs_generic_read(char * dest,ssize_t nb,struct fichier * fich)
{
    int i=0;
    struct vfs_fichier send;
    struct vfs_rep * rep;

    //    printk("vfs_generic_read : %x %d\n",dest,nb);

    while (nb>=sizeof(struct vfs_fichier))
    {
        rep = getbyint(fich->data,fich->pos);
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

int vfs_generic_open(struct fichier * fich,const char * name,int type,struct vfs_rep * vfs)
{
    int i = 0;
    struct vfs_rep * j;

    j=vfs_get_rep_null(name,root);

    if(j==NULL)
    {
        // encore une derniere chance, au cas ou c'est le "/"
        while(name[0]=='/') name++;
        if(strlen(name)!=0)
        {   // et non, c'est pas lui
            return -ENOFILE;
        } else
        {
            // et oui, c'est lui
            j=root;
        }
    }

    fich->data = j;

    fich->pos = 0;

    fich->read = &vfs_generic_read;
    fich->close = &vfs_generic_close;
    fich->write = NULL;
    fich->ioctl = NULL;

    return i;

}


int vfs_init()
{
    root = (struct vfs_rep *)kalloc(sizeof(struct vfs_rep));
    root->name = (char *)kalloc(1);
    root->name[0]='\0';
    root->next = NULL;
    root->pere = NULL;
    root->fils = NULL;
    root->open = vfs_generic_open;
    return 0;
}

static int get_size(const char * file)
{
    int i=0;
    while(*file!='/')
    {
        if(*file=='\0') return -1;
        file++;
        i++;
    }

    return i;
}

static struct vfs_rep * getbyint(struct vfs_rep * racine,int n)
{
    struct vfs_rep * tmp=racine->fils;
    while(n>0)
    {
        if(tmp==NULL) return NULL;
        tmp=tmp->next;
        n--;
    }
    return tmp;
}


static struct vfs_rep * getnbyname(struct vfs_rep * racine,const char * file,int n)
{
    struct vfs_rep * tmp;
    tmp=(struct vfs_rep *)racine->fils;
    while(tmp!=NULL)
    {
        if (!strncmp(file,tmp->name,n) && tmp->name[n] == '\0') return tmp;
        tmp=tmp->next;
    }
    return NULL;
}

static struct vfs_rep * getbyname(struct vfs_rep * racine,const char * file)
{
    struct vfs_rep * tmp;
    tmp=racine->fils;
    while(tmp!=NULL)
    {
        if (!strcmp(file,tmp->name)) return tmp;
        tmp=tmp->next;
    }
    return NULL;
}

static int add_to_rep(struct vfs_rep * pere,struct vfs_rep * fils)
{
    fils->next=pere->fils;
    pere->fils=fils;

    return 0;
}

int remove_from_rep(struct vfs_rep * pere,struct vfs_rep * fils)
{
    struct vfs_rep * tmp,*tmp2;
    tmp2=NULL;
    tmp=pere->fils;
    while(tmp!=fils && tmp !=NULL)
    {
        tmp2=tmp;
        tmp=tmp->next;
    }
    if(tmp == NULL)
    {
        return -1;
    }
    if(tmp2==NULL) // c'est le premier fils
    {
        pere->fils=tmp->next;
    } else
    {
        tmp2->next=tmp->next;
    }
    return 0;
}

// TODO : virer le récursif, on est en taille de pile limitée...
struct vfs_rep * vfs_get_rep(const char * file,struct vfs_rep * racine)
{
    int i;
    const char * curr = file;
    struct vfs_rep * tmp,*tmp2;

    //    printk("vfs_get_rep : entrée file=%s\n",file);
    tmp=racine->fils;
    if (tmp==NULL) return racine;

    while (*curr == '/') curr ++;

    i=get_size(curr);


    //    printk("vfs_get_rep : %s + %d => %s\n",file,i,curr);

    if(i==-1)
    {
        tmp2 = getbyname(racine,curr);
        if(tmp2==NULL) return racine;
        return tmp2;
    }

    tmp2 = getnbyname(racine,curr,i);
    //    printk(" tmp2 : %x\n",tmp2);
    if(tmp2==NULL) return racine;

    return vfs_get_rep(curr+i,tmp2);

}

// TODO : virer le récursif, on est en taille de pile limitée...
int vfs_get_chaine_taille(const char * file,struct vfs_rep * racine)
{
    int i,j=0;
    const char * curr = file;
    struct vfs_rep * tmp,*tmp2;

    tmp=racine->fils;
    if (tmp==NULL) return 0;

    while (*curr == '/') 
    {
        curr ++;
        j++;
    }

    i=get_size(curr);



    if(i==-1)
    {
        return j+strlen(curr);
    }

    tmp2 = getnbyname(racine,curr,i);
    if(tmp2==NULL) return j;

    return i+j+vfs_get_chaine_taille(curr+i,tmp2);

}

// TODO : virer le récursif, on est en taille de pile limitée...
struct vfs_rep * vfs_get_rep_null(const char * file,struct vfs_rep * racine)
{
    int i;
    const char * curr = file;
    struct vfs_rep * tmp,*tmp2;

    while (*curr == '/') curr ++;

    if (*curr == '\0') return racine;

    tmp=racine->fils;
    if (tmp==NULL) return NULL;

    i=get_size(curr);

    if(i==-1)
    {
        tmp2 = getbyname(racine,curr);
        return tmp2;
    }

    tmp2 = getnbyname(racine,curr,i);
    if(tmp2==NULL) return NULL;

    return vfs_get_rep_null(curr+i,tmp2);

}

int vfs_mount(const char * dest, struct fs_driver * fs, struct block_dev * device)
{
    struct vfs_rep * tmp, *tmp2;
    //    struct vfs_ref *tmp3;
    int i;
    const char * curr = dest;

    tmp = root;

    while (*curr == '/') curr ++;

    while((i=get_size(curr))!=-1)
    {
        tmp2=getnbyname(tmp,curr,i);
        if (tmp2==NULL)
        {
            tmp2 = (struct vfs_rep *)kalloc(sizeof(struct vfs_rep));
            if (tmp2 == NULL) return -1;
            memset(tmp2, 0, sizeof(struct vfs_rep));
            tmp2->name = (char*)kalloc(i+1);
            if (tmp2->name == NULL) {
                kfree(tmp2);
                return -1;
            }
            memcpy(tmp2->name,curr,i);
            tmp2->name[i]=0;
            //	    printk("creation du noeud %s\n",tmp2->name);
            tmp2->pere=tmp;
            tmp2->fils=NULL;
            tmp2->next=NULL;
            tmp2->open=vfs_generic_open;
            tmp2->umount = NULL;
            tmp2->owner = current->uid;
            add_to_rep(tmp,tmp2);
        }
        curr += i;

        while (*curr == '/') curr ++;
        tmp = tmp2;
    }
    tmp2=getbyname(tmp,curr);
    if (tmp2==NULL)
    {
        tmp2 = (struct vfs_rep *)kalloc(sizeof(struct vfs_rep));
        if (tmp2 == NULL) return -1;
        memset(tmp2, 0, sizeof(struct vfs_rep));
        tmp2->name = (char*)kalloc(strlen(curr)+1);
        if (tmp2->name == NULL) {
            kfree(tmp2);
            return -1;
        }
        strcpy(tmp2->name,curr);
        //	printk("creation de la feuille %s\n",tmp2->name);
        tmp2->pere=tmp;
        tmp2->fils=NULL;
        tmp2->next=NULL;
        tmp2->owner = current->uid;
        i=fs->mount(tmp2,device,fs);
        if (i != 0) {
            kfree(tmp2->name);
            kfree(tmp2);
            return i;
        }
        add_to_rep(tmp,tmp2);
        return 0;
    }else if (tmp2->umount==NULL && tmp2->open==vfs_generic_open && ((tmp2->owner == current->uid) || (current->uid == 0)))
    {
        tmp2->owner = current->uid;
        // TODO: clean system if failed
        return fs->mount(tmp2,device,fs);
    }

    return -1;
}

static int clean_up(struct vfs_rep * racine)
{
    struct vfs_rep * tmp;
    if (racine == NULL || racine->pere == NULL) return 0;
    tmp = racine->pere;
    remove_from_rep(tmp,racine);
    kfree(racine->name);
    kfree(racine);
    if(tmp != root && tmp->fils==NULL && tmp->umount==NULL) return clean_up(tmp);
    else return 0;
}

int vfs_umount(const char * dest)
{
    struct vfs_rep * tmp;
    //struct vfs_rep *tmp2;
    tmp = vfs_get_rep_null(dest,root);
    if (tmp==NULL) return -ENOFILE;
    if(tmp->owner!=current->uid && current->uid != 0)
    {
        return -ENOPERM;
    }

    if (tmp->umount==NULL) return -1;
    tmp->umount(tmp);
    if (tmp->fils!=NULL)
    {
        tmp->umount=NULL;
        tmp->open=vfs_generic_open;
    } else
    {
        clean_up(tmp);
    }
    return 0;
}

int vfs_open(struct fichier * p,const char * name,int type)
{
    struct vfs_rep * tmp;
    int i;

    //    printk("vfs_open %s\n",name);
    tmp = vfs_get_rep(name,root);
    i=vfs_get_chaine_taille(name,root);
    //    printk("get: %s %x\n",name+i,tmp->open);
    return tmp->open(p,name+i,type,tmp);
}

int vfs_exec(const char * name,int console,int block)
{
    struct vfs_rep * tmp;
    int i;

    tmp = vfs_get_rep(name,root);
    i=vfs_get_chaine_taille(name,root);
    if(tmp->exec == NULL) return -1;
    return(tmp->exec(name+i,console, block,tmp));
}

