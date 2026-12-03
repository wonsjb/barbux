/* $Id: dummy.c,v 1.1 2006/09/26 01:35:40 rmp91 Exp $ */

/*
 * dummy.c
 *
 * Dummy MM functions definition used for developement purposes only
 */

#include <memprocess.h>
#include <memzone.h>

struct Space {
	int dummy;
};

int create_mem_process(MemProc * memProc, struct process * proc)
{
	return 0;
}

int mm_delete_space(struct Space * space)
{
	return 0;
}

int kernel_clean(MemProc * memProc)
{
	return 0;
}

int free_mem_process(unsigned long cr3, unsigned int meminfo)
{
	return 0;
}

unsigned long mm_get_cr3(struct Space * uspace)
{
	return 0;
}



