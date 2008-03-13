#ifndef __STDDEF_BARBUX_LIBC_HEADER_
#define __STDDEF_BARBUX_LIBC_HEADER_

#include <btypes.h>

#define offsetof(T,F) ((unsigned int)((char *)&((T *)0L)->F - (char *)0L))

#endif
