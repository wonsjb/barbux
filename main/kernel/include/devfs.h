/* $Id: devfs.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __BARBUX_DEVFS_HEADER_FILE
#define __BARBUX_DEVFS_HEADER_FILE

#include<vfs.h>

struct devfs_file
{
    char * name;
    int (*open)(int param,struct process * p,int type);
    int count;
    int param;
    

    struct devfs_file * next;
};

int devfs_mount(struct vfs_rep * vfs);
int devfs_register(char * name, int (*open)(int param,struct process * p,int type),int param);
int devfs_unregister(char * name);
int devfs_open(struct process * p,char * name,int type,struct vfs_rep * vfs);


#endif
