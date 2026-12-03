#ifndef	_BED_H_
#define	_BED_H_

#include "temps.h"
#include "sl.h"
#include "parse_cl.h"
#include "bed_file.h"
#include "print.h"
#include "panic.h"
#include "bed_user.h"
#include "bed_mem.h"
#include "event.h"

#ifndef NULL
#define	NULL		(void*)0
#endif

#define BED_BLOCK	4096

#define min(a,b)	(a<b?a:b)
#define max(a,b)	(a<b?b:a)

void die(void);

#endif	/* _BED_H_ */
