/************************************************
 * Barbux Virtual File System implantation
 *
 *
 *
 ***********************************************/

#include<stdio.h>
#include<erreur.h>
#include <vfs.h>
#include <process.h>
#include <fichier.h>
#include <kalloc.h>
#include <string.h>

struct vfs_rep * root;
struct vfs_rep * vfs_get_rep_null(char * file,struct vfs_rep * racine);

int vfs_generic_close(struct fichier * fich)
{
    return 0;
}

int vfs_generic_read(void * dest,int nb,struct fichier * fich)
{
    return 0;    
}

static char bu[256];

int vfs_generic_open(struct process * p,char * name,int type,struct vfs_rep * vfs)
{
    int i;
    struct vfs_rep * j;
    i=get_first_libre(p->fichier);
    if(i==-1)
    {
        return -6;
    }
    get_cr3(p->context->cr3);
    strncpy(bu,name,255);
    get_system_cr3();
    p->fichier[i]=(struct fichier*)kalloc(sizeof(struct fichier));
    p->fichier[i]->nb=i;
    j=vfs_get_rep_null(name,root);


    if(j==NULL)
    {
        kfree(p->fichier[i]);
        p->fichier[i]=NULL;
        return -ENOFILE;
    }

    p->fichier[i]->data = j;

    p->fichier[i]->pos = 0;
    
    p->fichier[i]->read = &vfs_generic_read;
    p->fichier[i]->close = &vfs_generic_close;
    p->fichier[i]->write = NULL;
    p->fichier[i]->ioctl = NULL;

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

static int get_size(char * file)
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

static struct vfs_rep * getnbyname(struct vfs_rep * racine,char * file,int n)
{
    struct vfs_rep * tmp;
    tmp=(struct vfs_rep *)racine->fils;
    while(tmp!=NULL)
    {
	if (!strncmp(file,tmp->name,n)) return tmp;
	tmp=tmp->next;
    }
    return NULL;
}
	
static struct vfs_rep * getbyname(struct vfs_rep * racine,char * file)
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
struct vfs_rep * vfs_get_rep(char * file,struct vfs_rep * racine)
{
    int i;
    char * curr = file;
    struct vfs_rep * tmp,*tmp2;

    tmp=racine->fils;
    if (tmp==NULL) return racine;
    
    while (*curr == '/') curr ++;

    i=get_size(curr);

    
    
    if(i==-1)
    {
	tmp2 = getbyname(racine,curr);
	if(tmp2==NULL) return racine;
	return tmp2;
    }
    
    tmp2 = getnbyname(racine,curr,i);
    if(tmp2==NULL) return racine;
    
    return vfs_get_rep(curr+i,tmp2);
    
}

// TODO : virer le récursif, on est en taille de pile limitée...
int vfs_get_chaine_taille(char * file,struct vfs_rep * racine)
{
    int i,j=0;
    char * curr = file;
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
    
    return j+vfs_get_chaine_taille(curr+i,tmp2);
    
}

// TODO : virer le récursif, on est en taille de pile limitée...
struct vfs_rep * vfs_get_rep_null(char * file,struct vfs_rep * racine)
{
    int i;
    char * curr = file;
    struct vfs_rep * tmp,*tmp2;

    tmp=racine->fils;
    if (tmp==NULL) return racine;
    
    while (*curr == '/') curr ++;

    i=get_size(curr);

    
    
    if(i==-1)
    {
	tmp2 = getbyname(racine,curr);
	return tmp2;
    }
    
    tmp2 = getnbyname(racine,curr,i);
    if(tmp2==NULL) return NULL;
    
    return vfs_get_rep(curr+i,tmp2);
    
}

int vfs_mount(char * dest, int (*mount)(struct vfs_rep * racine))
{
    struct vfs_rep * tmp,*tmp2,*tmp3;
    int i;
    char * curr = dest;
    
    tmp = root;

    while (*curr == '/') curr ++;
    
    while((i=get_size(curr))!=-1)
    {
	tmp2=getnbyname(tmp,curr,i);
	if (tmp2==NULL)
	{
	    tmp2 = (struct vfs_rep *)kalloc(sizeof(struct vfs_rep));
	    tmp2->name = (char*)kalloc(i+1);
	    memcpy(tmp2->name,curr,i);
	    tmp2->name[i]=0;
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
	tmp2->name = (char*)kalloc(strlen(curr)+1);
	strcpy(tmp2->name,curr);
	tmp2->pere=tmp;
	tmp2->fils=NULL;
	tmp2->next=NULL;
	tmp2->owner = current->uid;
	i=mount(tmp2);
	add_to_rep(tmp,tmp2);
	return i;
    }else if (tmp2->umount==NULL && tmp2->open==vfs_generic_open && ((tmp2->owner == current->uid) || (current->uid == 0)))
    {
	tmp2->owner = current->uid;
	return mount(tmp2);
    }
    
    return -1;
}

static int clean_up(struct vfs_rep * racine)
{
    struct vfs_rep * tmp;
    tmp = racine->pere;
    remove_from_rep(tmp,racine);
    kfree(racine->name);
    kfree(racine);
    if(tmp->fils==NULL && tmp->umount==NULL) return clean_up(tmp);
    else return 0;
}

int vfs_umount(char * dest)
{
    struct vfs_rep * tmp,*tmp2;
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

int vfs_open(struct process * p,char * name,int type)
{
    struct vfs_rep * tmp;
    int i;
    
    tmp = vfs_get_rep(name,root);
    i=vfs_get_chaine_taille(name,root);
    tmp->open(p,name+i-1,type,tmp);
}
