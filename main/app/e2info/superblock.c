#include "superblock.h"

superblock sb_info;

int read_superblock () 
{
	char block[512];
	seek(hd_desc, 1024, FROM_BEG);
	if(read(hd_desc, &sb_info, 512) != 512) 
	{
		return -1;
	}
	
	return 0;
}

void print_superblock () 
{
	printf("Nombre d'inodes/blocs : %d/%d\n", sb_info.inodes_count, sb_info.blocks_count);
	printf("Nombre de blocs reserves a uid %d, gid %d : %d\n", sb_info.def_resuid, sb_info.def_resgid, sb_info.reserved_blocks_count);
	printf("Nombre d'inodes/blocs libres : %d/%d\n", sb_info.free_inodes_count, sb_info.free_blocks_count);
	printf("Premier bloc de donnees : %d\n", sb_info.first_data_block);
	printf("Taille d'une inode/bloc/fragment : %d/%d/%d\n", sb_info.inode_size, 1 << (10+sb_info.block_size), sb_info.fragment_size);
	printf("Nombre d'inodes/blocs/fragments par groupe : %d/%d/%d\n", sb_info.inodes_per_group, sb_info.blocks_per_group, sb_info.fragments_per_group);
	printf("Date du dernier montage/modification : %d/%d\n", sb_info.mtime, sb_info.wtime);
	printf("Nombre de montages/maximum : %d/%d\n", sb_info.mnt_count, sb_info.max_mnt_count);
	printf("Numero magique : %d\n",sb_info.magic);
	printf("Etat : %d\n",sb_info.state);
	printf("Comportement en cas d'erreurs : %d\n", sb_info.errors);
	printf("Revision/Createur : %d.%d/%d\n", sb_info.rev_level, sb_info.minor_rev_level);
	printf("Date de la derniere verification/Periode : %d/%d\n", sb_info.last_check, sb_info.checkinterval, sb_info.creator_os);
	printf("Premiere Inode : %d\n", sb_info.first_inode);
	printf("Superbloc du groupe : %d\n", sb_info.block_group_nr);
// Non affiches : je ne sais pas a quoi ca correspond et besoin de place a l'ecran
//	printf("Bitmap des fonctionnalites compatibles ? : %d\n",sb_info.feature_compat);
//	printf("Bitmap des fonctionnalites incompatibles ? : %d\n", sb_info.feature_incompat);
//	printf("Bitmap des fonctionnalites compatibles ro ? : %d\n", sb_info.feature_ro_compat);
	printf("UUID : %16s\n",sb_info.uuid);
	printf("Nom de volume : %16s\n", sb_info.volume_name);
	printf("Dernier point de montage : %64s\n", sb_info.last_mounted);
	printf("Nombre de blocs a allouer a la creation d'un fichier : %d\n",sb_info.prealloc_blocks);
	printf("Nombre de blocs a allouer a la creation d'un repertoire : %d\n", sb_info.prealloc_dir_blocks);
}
