#include <stdio.h>

#include "version.h"

int
get_major_version(void)
{
	return BED_MAJOR;
}

int
get_minor_version(void)
{
	return BED_MINOR;
}

int
get_state_version(void)
{
	return BED_STATE;
}

const char*
get_version(void)
{
	return VERSION;
}

