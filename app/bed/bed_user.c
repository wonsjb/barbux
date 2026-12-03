#include "bed.h"

char *home="/floppy/";

int bed_get_uid(void)
{
	return 666;
}

int bed_get_gid(void)
{
	return 666;
}

const char *bed_get_home(void)
{
	return home;
}
