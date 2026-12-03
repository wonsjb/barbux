/* $Id: bkdb.c,v 1.3 2006/11/11 16:50:43 rmp91 Exp $ */

/*
 * bkdb.c
 *
 * Barbux Kernel DeBugger
 * 
 */

#include <barbux.h>
#include <panic.h>
#include <syms.h>
#include <bkdb.h>
#include <string.h>
#include <idt.h>

#define MAX_TRACE_LEN 32

static void do_print_call_trace (int max_count, void *ebp, int (*printfn)(const char *fmt, ...));

static int call_trace_in_progress = 0;

void print_call_trace(void * ebp, int (*printfn)(const char *fmt, ...))
{
	if (call_trace_in_progress == 1)
		printfn("Faulted while building call trace, aborting...\n");
	else {
		/* If no ebp supplied, take current */
		if (!ebp)
			ebp = (void *) get_ebp();
		call_trace_in_progress = 1;
		do_print_call_trace(MAX_TRACE_LEN, ebp, printfn);
		call_trace_in_progress = 0;
	}
}

static inline int valid_kernel_ptr(const void *ptr)
{
	vaddr_t addr = (vaddr_t) ptr;
	return (addr >= 0x1000 && (addr & 0x3) == 0);
}

static void do_print_call_trace (int max_count, void *ebp, int (*printfn)(const char *fmt, ...))
{
	int i = 0;
	vaddr_t *p = (vaddr_t *) ebp;
	vaddr_t *next_p;
    vaddr_t eip;
    struct symbol *s;
    struct trap_frame *tf;

	if (!valid_kernel_ptr(p))
		return;

	eip = p[1];

	while (i < max_count)
	{
        /* Out of kernel range? bail out */
        if (!symbol_in_kernel_range(eip)) {
            break;
        }
        if (!valid_kernel_ptr(p)) {
            break;
        }
        
        s = symbol_lookup_by_addr(eip);
        /* Simple case: no sym table */
        if (s == NULL) {
			printfn("<unknown symbol> at 0x%.8x\n", eip);
            next_p = (vaddr_t *) *p;
            if (!valid_kernel_ptr(next_p) || next_p <= p)
                 break;
            p = next_p;
            eip = p[1];
		    i++;
            continue;
        }
        /* We know the sym name, check for special cases */
        if (!strncmp(s->name, "irq_entry_", 10)) {
            printfn("<IRQ %s>\n", s->name + 10);
            tf = (struct trap_frame *) *p;
            if (!valid_kernel_ptr(tf))
                break;
            p = (vaddr_t *) tf->ebp;
            eip = tf->eip;
        }
        else if (!strncmp(s->name, "trap_entry_", 11)) {
            printfn("<Trap %s>\n", s->name + 11);
            tf = (struct trap_frame *) *p;
            if (!valid_kernel_ptr(tf))
                break;
            p = (vaddr_t *) tf->ebp;
            eip = tf->eip;
        }
        else if (!strcmp(s->name, "system_call")) {
            tf = (struct trap_frame *) *p;
            if (!valid_kernel_ptr(tf))
                break;
            printfn("<System call %d>\n", tf->eax);
            break;
        }
        else {
            printfn("%s() at %s+0x%x\n", s->name, s->name,
                eip - s->addr);
            next_p = (vaddr_t *) *p;
            if (!valid_kernel_ptr(next_p) || next_p <= p)
                break;
            p = next_p;
            eip = p[1];
        }
        i++;
	}
}

