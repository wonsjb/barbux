/* $Id: bkdb.c,v 1.2 2006/10/10 21:59:30 rmp91 Exp $ */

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

#define MAX_TRACE_LEN 32

static int build_call_trace (void **trace, int max_count, void *ebp);
static void do_print_call_trace(void **trace, int count, int (*printfn)(const char *fmt, ...));

static int call_trace_in_progress = 0;

void print_call_trace(void * ebp, int (*printfn)(const char *fmt, ...))
{
	void *trace[MAX_TRACE_LEN];
	int count;

	if (call_trace_in_progress == 1)
		printfn("Faulted while building call trace, aborting...\n");
	else {
		/* If no ebp supplied, take current */
		if (!ebp)
			ebp = (void *) get_ebp();
		call_trace_in_progress = 1;
		count = build_call_trace(trace, MAX_TRACE_LEN, ebp);
		do_print_call_trace(trace, count, printfn);
		call_trace_in_progress = 0;
	}
}

static int build_call_trace (void **trace, int max_count, void *ebp)
{
	int i = 0;
	uint32_t *p = ebp;

	while (i < max_count)
	{
		if (p == NULL)
			break;
		trace[i] = (void *) p[1];
		p = (uint32_t *) *p;
		i++;
	}
	return i;
}

static void do_print_call_trace (void **trace, int count, int (*printfn)(const char *fmt, ...))
{
	int i;
	struct symbol *s;

	printfn("Call trace:\n");

	for (i = 0; i < count; i++)
	{
		s = symbol_lookup_by_addr((vaddr_t) trace[i]);
		if (s)
			printfn("%s() at %s+0x%x\n", s->name, s->name,
				((vaddr_t) trace[i]) - s->addr);
		else
			printfn("<unknown symbol> at 0x%.8x\n", trace[i]);
	}	
}

