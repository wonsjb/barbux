/* $Id: ext2fs.c,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

#include <devfs.h>
#include <ext2fs.h>
#include <vfs.h>
#include <list.h>
#include <kalloc.h>
#include <string.h>
#include <stdio.h>
#include <erreur.h>
#include <fichier.h>
#include <string.h>

int ext2_mount(struct vfs_rep * vfs)
{
    vfs->open = devfs_open;

    return 0;
}
