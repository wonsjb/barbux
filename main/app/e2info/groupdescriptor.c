#include "groupdescriptor.h"

group_descriptor ** gd_info;

int read_groupdescriptors ( void )
{
	char buff[1024];

	int nb_gd, i, j, cur_offset, cur_offset_beg, nb_512, cur_index;
	
	nb_gd = sb_info.blocks_count / sb_info.blocks_per_group + 1;
	gd_info = (group_descriptor **) malloc(nb_gd * sizeof(group_descriptor *));
	cur_offset_beg = cur_offset = 1024 + (1 << (10 + sb_info.block_size));
	nb_512 = (nb_gd * sizeof(group_descriptor)) / 512 + 1; // Normalement ca tombe juste
	seek(hd_desc, cur_offset, FROM_BEG);
	printf("cur_offset : %d\n", cur_offset);
	for(i = 0 ; i<nb_512, i*512/sizeof(group_descriptor)+j < nb_gd ; i++)
	{
		if(read(hd_desc, buff, 512) != 512)
			return -1;
		for(j = 0 ; j < 512 / sizeof(group_descriptor), i*512/sizeof(group_descriptor)+j < nb_gd ; j ++) 
		{
			cur_index = i*512/sizeof(group_descriptor) + j;
			gd_info[cur_index] = (group_descriptor *)malloc(sizeof(group_descriptor));
			memcpy(gd_info[cur_index], &(buff[j * sizeof(group_descriptor)]), sizeof(group_descriptor));
		}
	}
	return 0;
}
		
void print_groupdescriptors ( void )
{
	int nb_gd = sb_info.blocks_count / sb_info.blocks_per_group + 1;
	int i;
	char c;

	for (i = 0; i < nb_gd; i++)
	{
		printf("Group descriptor : %d\n", i);
		printf("Bloc du bitmap des blocs : %d\n", gd_info[i]->block_bitmap);
		printf("Bloc du bitmap des inodes : %d\n", gd_info[i]->inode_bitmap);
		printf("Bloc de la table des inodes : %d\n", gd_info[i]->inode_table);
		printf("Inodes libres : %d\n", gd_info[i]->free_inodes_count);
		printf("Blocs libres : %d\n", gd_info[i]->free_blocks_count);
		printf("Nombre de repertoires : %d\n", gd_info[i]->used_dirs_count);
		read(0, &c, 1);
	}
}
