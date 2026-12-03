/* $Id: module.h,v 1.5 2006/10/21 14:33:34 rmp91 Exp $ */

/*
 * module.h
 * 
 * Kernel module structures and prototypes
 */

#ifndef _MODULE_H_
#define _MODULE_H_

#ifdef KERNEL
#include <btypes.h>
#else
#include <stdint.h>
#endif


/*
 * Header identifying a Barbux kernel module
 */

struct bmodule_header {
	uint32_t magic;		/* Magic number to identify Barbux modules */
	uint32_t model;		/* Unique ID used by handler to identify it */
	uint32_t size;		/* Module size (w/o header) in bytes */
	uint32_t cksum;		/* 32 bits checksum */
};

#define BMODULE_MAGIC	0x444f4d42	/* ASCII "BMOD" */


#ifdef KERNEL

#include <list.h>

/*
 * Module handlers
 */

struct bmodule;

struct bmodule_handler {
	struct list_head link;			/* Links for kernel/module.c internals */
	struct list_head modules;		/* Attached module */
	void (*init)(void);			/* Init the module handler, ran once if not NULL */
	int (*match)(struct bmodule_header *);	/* Check if a handler can handle a module
						   Should return 1 if it can, 0 if not */
	int (*attach)(struct bmodule *);	/* Attach the module to the handler (0 = OK) */
	int (*detach)(struct bmodule *);	/* Detach the module from the handler (0 = OK) */
	void (*destroy)(void);			/* Cleanup code, if needed */
};

void bmodule_handler_register(struct bmodule_handler *); /* Register a module handler,
							  see module_handlers_init() in kernel/module.c */
void bmodule_handler_destroy(struct bmodule_handler *);	 /* Remove a module handler from list */


/*
 * The module themselves
 */

struct bmodule {
	struct list_head link;			/* Links for kernel/module.c internals */
	struct bmodule_header *header;
	struct bmodule_handler *handler;	/* Pointer to assignated handler, if any */
	vaddr_t addr;				/* VA of the module */
};

void bmodules_init(void);		/* Init the module subsystem */
void bmodules_startup(void);		/* Load and start the kernel modules, if any */
int bmodule_load(paddr_t, size_t);	/* Probe and load a module given pa and size */

/* Multiboot specific funtions */
#include <multiboot.h>	/* XXX: **** GNU using a "module" struct w/o prefix */
int mb_load_modules(struct multiboot_info *);

#endif	/* KERNEL */

#endif	/* _MODULE_H_ */

