/* $Id: bkdb.c,v 1.1 2006/10/08 22:22:50 rmp91 Exp $ */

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

void print_call_trace(void *ebp, int (*printfn)(const char *fmt, ...))
{
	void *trace[MAX_TRACE_LEN];
	int count;

	count = build_call_trace(trace, MAX_TRACE_LEN, ebp);
	do_print_call_trace(trace, count, printfn);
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

    printfn("Call trace:\n");

    for (i = 0; i < count; i++)
    {
        printfn("in <0x%.8x>\n", trace[i]);
    }
}

