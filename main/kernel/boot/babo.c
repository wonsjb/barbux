/* $Id: babo.c,v 1.1 2006/09/26 01:35:40 rmp91 Exp $ */

/*
 * babo.c
 *
 * BArbux BOotstrap for Multiboot loaders
 */

#include <btypes.h>
#include <paging.h>
#include <multiboot.h>

vaddr_t bootstrap(uint32_t, struct multiboot_info *, paddr_t);
void panic(const char *);

/*
 * bootstrap()
 * 
 * Prepare the MMU to run the Barbux image
 */

vaddr_t bootstrap(uint32_t magic, struct multiboot_info *mbi, paddr_t pgd_pa)
{
	paddr_t kernel_pa;
	struct module *kernel_mod;
	int i;
	uint32_t *pgd, *p;
	uint32_t entry;

	/* Check magic */
	if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
		panic("bad multiboot magic");

	/* Find kernel physical address */
	if (!(mbi->flags & 0x4) || mbi->mods_count == 0)
		panic("no kernel image");
	
	kernel_mod = (struct module *) mbi->mods_addr;
	kernel_pa = kernel_mod->mod_start;

	if (kernel_pa % PAGE_SIZE)
		panic("kernel image not on a page boundary");

	/* Zero out the PGD */
	pgd = (uint32_t *) pgd_pa;
	for (i = 0; i < PAGE_SIZE / sizeof(uint32_t); i++)
		pgd[i] = 0;
	
	/* Fill the tables */
	/* Identity mapping */
	p = (uint32_t *) (pgd_pa + PAGE_SIZE);
	entry = PG_TABLE_PRESENT | PG_TABLE_RW;
	for (i = 0; i < PAGE_SIZE / sizeof(uint32_t); i++, entry += PAGE_SIZE)
		p[i] = entry;
	/* Kernel mapping */
	p = (uint32_t *) (pgd_pa + (2 * PAGE_SIZE));
	entry = kernel_pa | PG_TABLE_PRESENT | PG_TABLE_RW;
	for (i = 0; i < (PAGE_SIZE * NBT_TABLES) / sizeof(uint32_t); i++, entry += PAGE_SIZE)
		p[i] = entry;

	/* Put entries in PGD */
	pgd[0] = (pgd_pa + PAGE_SIZE) | PG_DIR_PRESENT | PG_DIR_RW;
	p = &pgd[KERNEL_OFFSET >> L2_SHIFT];
	entry = (pgd_pa + (PAGE_SIZE * 2)) | PG_DIR_PRESENT | PG_DIR_RW;
	for (i = 0; i < NBT_TABLES; i++, entry += PAGE_SIZE)
		p[i] = entry;

	return (vaddr_t) KERNEL_OFFSET;
}

/*
 * panic()
 *
 * Emergency error display and shutdown
 */

void panic (const char *msg)
{
	char *out = (char *) 0xb8000;
	const char *s;

	s = "BABO panic: ";

	while (*s) {
		*out++ = *s++;
		*out++ = 0x7;
	}

	s = msg;

	while (*s) {
		*out++ = *s++;
		*out++ = 0x7;
	}

	/* Hang... */
	for (;;);
}

