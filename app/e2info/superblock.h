#ifndef __SUPERBLOCK_H__
#define __SUPERBLOCK_H__
#include "file.h"
#include "types.h"
#include "globals.h"

typedef struct superblock 
{
	__u32	inodes_count;			//4
	__u32	blocks_count;			//8
	__u32	reserved_blocks_count;		//12
	__u32	free_blocks_count;		//16
	__u32	free_inodes_count;		//20
	__u32	first_data_block;		//24
	__u32	block_size;			//28
	__u32	fragment_size;			//32
	__u32	blocks_per_group;		//36
	__u32	fragments_per_group;		//40
	__u32	inodes_per_group;		//44
	__u32	mtime;				//48
	__u32	wtime;				//52
	__u16	mnt_count;			//54
	__u16	max_mnt_count;			//56
	__u16	magic;				//58
	__u16	state;				//60
	__u16	errors;				//62
	__u16	minor_rev_level;		//64
	__u32	last_check;			//68
	__u32	checkinterval;			//72
	__u32	creator_os;			//76
	__u32	rev_level;			//80
	__u16	def_resuid;			//82
	__u16	def_resgid;			//84
	__u32	first_inode;			//88
	__u16	inode_size;			//90
	__u16	block_group_nr;			//92
	__u32	feature_compat;			//96
	__u32	feature_incompat;		//100
	__u32	feature_ro_compat;		//104
	__u8	uuid [16];			//120
	char 	volume_name [16];		//136
	char 	last_mounted [64];		//200
	__u32	algorithm_usage_bitmap;		//204
	__u8	prealloc_blocks;		//205
	__u8	prealloc_dir_blocks;		//206
	__u16	padding1;			//208
	__u32	reserved [76];			//512 Normalement c du remplissage a 1024, mais bon
} superblock;

extern superblock sb_info;

int read_superblock ( void );
void print_superblock ( void );
#endif
