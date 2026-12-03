#ifndef __ERROR_BARBUX_INCLUDE_FILE
#define __ERROR_BARBUX_INCLUDE_FILE

#include <btypes.h>

void error(err_t error, const char * fmt, ...);

#define errno current->_errno

/* No error */
#define ERR_NONE 0

/* FS errors */

#define ERR_BAD_FILE_TYPE 50
#define ERR_BAD_FS 51
#define ERR_FILE_NOT_FOUND 52

#endif

