/* $Id: version.h,v 1.1 2006/10/14 16:01:57 rmp91 Exp $ */

/*
 * version.h
 * 
 * Kernel version defines
 */

#ifndef _VERSION_H_
#define _VERSION_H_

/*
 * Barbux version contains 3 numbers:
 * - Major version, changed when major changes are done
 *	(ie: new design, massive rewrite, ...)
 * - Minor version, changed when a significant change is done
 *	(ie: new arch support, core feature rewrite, new core feature)
 * - Patch version, changed when small features are added.
 *	Successive patch version increase will eventually lead to a minor
 *	version increase.
 *	(ie: new driver, new kernel feature, collection of bugfixes, ...)
 */

#define BARBUX_MAJOR_VERSION	1
#define	BARBUX_MINOR_VERSION	0
#define BARBUX_PATCH_VERSION	42

#endif	/* _VERSION_H_ */

