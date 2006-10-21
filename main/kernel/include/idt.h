/* $Id: idt.h,v 1.1 2006/10/21 13:18:15 rmp91 Exp $ */

/*
 * idt.h
 *
 * i386 Interrupt Descriptor Table (IDT) handling
 */

#ifndef _IDT_H_
#define _IDT_H_

#define SAVE_ALL	\
    push %gs;		\
    push %fs;		\
    push %es;		\
    push %ds;		\
    pushl %ebp;		\
    pushl %edi;		\
    pushl %esi;		\
    pushl %edx;		\
    pushl %ecx;		\
    pushl %ebx;		\
    pushl %eax;

#define RESTORE_ALL	\
    popl %eax;		\
    popl %ebx;		\
    popl %ecx;		\
    popl %edx;		\
    popl %esi;		\
    popl %edi;		\
    popl %ebp;		\
    pop %ds;		\
    pop %es;		\
    pop %fs;		\
    pop %gs;

#ifndef __ASSEMBLY__
#include <btypes.h>
#include <segments.h>

typedef struct {
    uint32_t a, b;
} idt_entry_t;
extern idt_entry_t *idt;

static inline void _set_gate(idt_entry_t *e, uint32_t type, uint32_t dpl, void *addr)
{
	e->a = (KERNEL_CS << 16) | (((uint32_t) addr) & 0x0000ffff);
	e->b = (((uint32_t) addr) & 0xffff0000) | 0x8000 |
		((dpl & 0x3) << 13) | ((type & 0xf) << 8);
}

/* Setup an interrupt handler for a given vector */
#define set_intr_gate(n,addr) \
    _set_gate(&idt[n],0xe,0,addr)

/* Setup a trap handler for a given vector */
#define set_trap_gate(n,addr) \
    _set_gate(&idt[n],0xf,0,addr)

/* Setup a system call handler for a given vector */
#define set_system_gate(n,addr) \
    _set_gate(&idt[n],0xf,3,addr)


#endif	/* __ASSEMBLY__ */
#endif	/* _IDT_H_ */

