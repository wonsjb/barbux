
#include <console.h>
#include <panic.h>
#include <process.h>
#include <bstdarg.h>
#include <vsprintf.h>
#include <bkdb.h>
#include <interrupt.h>
#include <features.h>

void kernel_panic()
{
    cli();
    get_system_cr3();
    if (console_initialized)
        printk_r("\nKernel Panic");
    else
        early_printk("\nKernel Panic");
    for(;;) __asm__("hlt");
}

void panic(const char * fmt,...)
{
    va_list args;
    char buf[512];

    cli();
    get_system_cr3();

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    if (console_initialized)
    {
        printk_r("Kernel panic : %s\n",buf);
        if (current)
        {
            printk_r("Current process: %d\n", current->pid);
        }

	print_call_trace(NULL, printk_r);
    }
    else
    {
        early_printk ("Kernel panic : %s\n", buf);
	print_call_trace(NULL, early_printk);
    }
    for(;;) __asm__("hlt");
}

void assert (const char *file, int line, const char *func, const char *cond)
{
	panic("kernel diagnostic assertion false: \"%s\" at %s:%d in %s",
		cond, file, line, func);
}


