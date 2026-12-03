#include "types.h"
#include "globals.h"
#include "superblock.h"
#include "string.h"
#include "console.h"
#include "groupdescriptor.h"

int hd_desc;


int main()
{
	char c;
	hd_desc = open("/devfs/hda", 0);
	if(read_superblock( ))
	{
		printf("ERREUR DE LECTURE\n");
		return 0;
	}
	print_superblock( );
	read(0, &c, 1);	
	if(read_groupdescriptors ())
	{
		printf("Erreur de lecture \n");
		return 0;
	}
	print_groupdescriptors ();
	close(hd_desc);
	return 0;
}
