#ifndef __GROUPDESCRIPTOR_H__
#define __GROUPDESCRIPTOR_H__

#include "types.h"
#include "globals.h"
#include "superblock.h"

typedef struct group_descriptor {
	__u32	block_bitmap;
	__u32	inode_bitmap;
	__u32	inode_table;
	__u16	free_blocks_count;
	__u16	free_inodes_count;
	__u16	used_dirs_count;
	__u16	pad;
	__u32	reserved[3];
} group_descriptor;

extern group_descriptor **gd_info;

int read_groupdescriptors ( void );
void print_groupdescriptors ( void );


#endif
