/* $Id: prot.h,v 1.1 2006/09/21 14:34:03 rmp91 Exp $ */

/*
 * bvm/prot.h
 * 
 * Definitions of protections types for the BVM system
 * Based upon Mach/BSD VM
 */

#ifndef _BVM_PROT_H_
#define _BVM_PROT_H_

/* Arch-indep type to define protection codes */
typedef int bvm_prot_t;

/* Protection codes */
#define BVM_PROT_NONE		((bvm_prot_t) 0x0)	/* Nothing */
#define BVM_PROT_READ		((bvm_prot_t) 0x1)	/* Read */
#define BVM_PROT_WRITE		((bvm_prot_t) 0x2)	/* Write */
#define BVM_PROT_EXECUTE	((bvm_prot_t) 0x4)	/* Execute */

#endif	/* _BVM_PROT_H_ */

