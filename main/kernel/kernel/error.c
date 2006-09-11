
#include <error.h>
#include <process.h>

void error(err_t errnum, const char * fmt,...)
{
	current->_errno = errnum;
	//TODO : implement the second part
}

