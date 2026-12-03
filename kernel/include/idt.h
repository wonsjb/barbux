/* $Id: idt.h,v 1.2 2006/11/11 16:50:43 rmp91 Exp $ */

/*
 * idt.h
 *
 * i386 Interrupt Descriptor Table (IDT) handling
 */

#ifndef _IDT_H_
#define _IDT_H_

#define SAVE_ALL	\
    pushl %eax;     \
    movl %gs,%eax;  \
    pushl %eax;     \
    movl %fs,%eax;  \
    pushl %eax;     \
    movl %es,%eax;  \
    pushl %eax;     \
    movl %ds,%eax;  \
    pushl %eax;     \
    pushl %ebp;		\
    pushl %edi;		\
    pushl %esi;		\
    pushl %edx;		\
    pushl %ecx;		\
    pushl %ebx;		


#define RESTORE_ALL	\
    popl %ebx;		\
    popl %ecx;		\
    popl %edx;		\
    popl %esi;		\
    popl %edi;		\
    popl %ebp;		\
    popl %eax;		\
    movl %eax,%ds;  \
    popl %eax;		\
    movl %eax,%es;  \
    popl %eax;		\
    movl %eax,%fs;  \
    popl %eax;		\
    movl %eax,%gs;  \
    popl %eax;	

/* Offsets within saved trap frame */
#define TF_EBX      0x00
#define TF_ECX      0x04
#define TF_EDX      0x08
#define TF_ESI      0x0c
#define TF_EDI      0x10
#define TF_EBP      0x14
#define TF_DS       0x18
#define TF_ES       0x1c
#define TF_FS       0x20
#define TF_GS       0x24
#define TF_EAX      0x28
#define TF_CODE     0x2c
#define TF_EIP      0x30
#define TF_CS       0x34
#define TF_EFLAGS   0x38

#ifndef __ASSEMBLY__
#include <btypes.h>
#include <segments.h>

struct trap_frame {
	uint32_t ebx;
	uint32_t ecx;
	uint32_t edx;
	uint32_t esi;
	uint32_t edi;
	uint32_t ebp;
	uint32_t ds;
	uint32_t es;
	uint32_t fs;
	uint32_t gs;
	uint32_t eax;
	uint32_t code;
	uint32_t eip;
	uint32_t cs;
	uint32_t eflags;
    /* Only if trapped from user mode */
    uint32_t esp;
    uint32_t ss;
};

void trap_frame_dump(struct trap_frame *);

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

