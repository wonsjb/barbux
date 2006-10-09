
#include <console.h>
#include <panic.h>
#include <process.h>
#include <bstdarg.h>
#include <vsprintf.h>
#include <bkdb.h>

void kernel_panic()
{
    printk("\nKernel Panic");
    while(1);
}

void panic(const char * fmt,...)
{
    va_list args;
    int i;
    char buf[512];

    va_start(args, fmt);
    i = vsprintf(buf, fmt, args);
    va_end(args);
    if (console_initialized)
    {
        printk("Kernel panic : %s\n",buf);
        if (current)
        {
            printk ("Current process: %d\n", current->pid);
        }

	print_call_trace(get_ebp(), printk);
    }
    else
    {
        early_printk ("Kernel panic : %s\n", buf);
	print_call_trace(get_ebp(), early_printk);
    }
    while(1);
}

void assert (const char *file, int line, const char *func, const char *cond)
{
	panic("kernel diagnostic assertion false: \"%s\" at %s:%d in %s",
		cond, file, line, func);
}


