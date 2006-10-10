/* $Id: module.c,v 1.4 2006/10/10 21:59:30 rmp91 Exp $ */

/*
 * module.c
 *
 * kernel modules handling
 * 
 */

#include <barbux.h>
#include <panic.h>
#include <kalloc.h>
#include <module.h>
#include <syms.h>

static void bmodule_handlers_init(void);

/* Head of the handlers list */
/* XXX: no lock */
static struct list_head bmodule_handlers;

/*
 * bmodule_handler_init()
 *
 * Init the module handlers.
 * Kernel-embedded handlers must be declared here.
 */

static void bmodule_handlers_init(void)
{
	LIST_INIT(&bmodule_handlers);
	/* REGISTER IN-KERNEL HANDLERS HERE */
	bmodule_handler_register(&symtable_bmh);
}

static struct bmodule_handler *bmodule_probe(struct bmodule *);
static int bmodule_attach(struct bmodule *, struct bmodule_handler *);

static struct list_head bmodules_inactive;

/*
 * bmodule_handler_register()
 *
 * Add a handler to the handlers list
 */

void bmodule_handler_register(struct bmodule_handler *bmh)
{
	if (bmh->init)
		bmh->init();
	LIST_INIT(&bmh->modules);
	LIST_INSERT_TAIL(&bmodule_handlers, &bmh->link);
}

/*
 * bmodule_handler_destroy()
 *
 * Remove a handler to the handlers list, shutdown all asssociated modules
 */
 
void bmodule_handler_destroy(struct bmodule_handler *bmh)
{
	struct list_head *e;

	if (!LIST_EMPTY(&bmh->modules) && !bmh->detach)
		panic("Requesting destruction of a module owning handler without a detach() function");

	/* Detach (shutdown) all associated modules */
	for (e = LIST_HEAD(&bmh->modules); e; e = e->next)
	{
		if (bmh->detach((struct bmodule *) e))
			panic("Module detach() failure while destroying handler");
	}

	/* Move associated modules to the inactive list */
	LIST_MOVE_TAIL(&bmh->modules, &bmodules_inactive);
	LIST_REMOVE(&bmodule_handlers, &bmh->link);
	if (bmh->destroy)
		bmh->destroy();
}


/*
 * bmodules_init()
 *
 * Init the Barbux Kernel Modules subsystem
 */
 
void bmodules_init(void)
{
	/* No modules loaded for now */
	LIST_INIT(&bmodules_inactive);

	/* Init the module handlers */
	bmodule_handlers_init();
}

/*
 * bmodule_probe()
 *
 * Probe for a module handler usable with a given module
 */

static struct bmodule_handler *bmodule_probe(struct bmodule *bm)
{
	struct bmodule_handler *bmh;
	struct list_head *e;

	LIST_FOREACH(&bmodule_handlers, e)
	{
		bmh = (struct bmodule_handler *) e;
		if (bmh->match(bm->header))
			return bmh;
	}
	return NULL;
}

/*
 * bmodule_probe()
 *
 * Attach a module to a module handler
 */
 
static int bmodule_attach(struct bmodule *bm, struct bmodule_handler *bmh)
{
	bm->handler = bmh;
	LIST_INSERT_TAIL(&bmh->modules, &bm->link);
	if (!bmh->attach(bm))
		return 0;

	/* Something went wrong, detach module */
	bm->handler = NULL;
	LIST_REMOVE(&bmh->modules, &bm->link);
	return 1;
}


/*
 * bmodule_load()
 *
 * Load and run a module
 */

int bmodule_load(paddr_t pa, size_t sz)
{
	struct bmodule *bm;
	struct bmodule_header *bh;
	struct bmodule_handler *bmh;
	uint32_t cksum = 0;

	if (sz < sizeof (struct bmodule_header))
		return -1;
	
	/* XXX BVM: use pmap_kenter() or something */
	bh = (struct bmodule_header *) pa;

	/* Check magic */
	if (bh->magic != BMODULE_MAGIC)
		return -1;		/* Not enough mana */

	cksum = bh->magic;
	cksum += bh->model;
	cksum += bh->size;
	cksum += bh->cksum;

	if (cksum)
		return -1;

	/* We're sure we are gonna load it, allocate the struct */
	bm = (struct bmodule *) kalloc(sizeof(struct bmodule));
	if (!bm)
		return -1;
	
	LIST_INIT(&bm->link);
	bm->header = bh;
	bm->handler = NULL;
	bm->addr = pa + sizeof(struct bmodule_header);

	bmh = bmodule_probe(bm);
	if (bmh) {
		if (!bmodule_attach(bm, bmh))
			return 0;
		printk("bmodule_load(): module attach failed (model %x, size %d)\n",
			bh->model, bh->size);
	}
	else {
		/* No handler found */
		printk("bmodule_load(): unhandled module (model %x, size %d)\n",
			bh->model, bh->size);
	}
	LIST_INSERT_TAIL(&bmodules_inactive, &bm->link);
	return 0;
}


/*
 * mb_load_modules()
 *
 * Locate and handle the modules loaded by multiboot
 */

int mb_load_modules(struct multiboot_info *mbi)
{
	struct module *m;
	unsigned long i;
	int ret;
	int count = 0;

	/* Check if any module was loaded with the kernel */
	if (!(mbi->flags & 0x8) || mbi->mods_count == 0)
		return 0;

	/* XXX: will probably need to be fixed for BVM */
	m = (struct module *) mbi->mods_addr;

	for (i = 0; i < mbi->mods_count; i++)
	{
		ret = bmodule_load(m[i].mod_start, m[i].mod_end - m[i].mod_start);
		if (!ret) {
			printk("Module %s loaded successfully\n", 
				(const char *) m[i].string);
			count++;
		}
		else
			printk("Failed to load module %s!\n",
				(const char *) m[i].string);
	}

	return 0;
}

