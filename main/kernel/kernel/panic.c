
#include <console.h>
#include <panic.h>
#include <process.h>
#include <debug.h>
#include <bstdarg.h>
#include <vsprintf.h>

void kernel_panic()
{
    printk("\nKernel Panic");
    while(1);
}

void print_call_trace (void **trace, int count)
{
    int i;

    printk ("Call trace:\n");

    for (i = 0; i < count; i++)
    {
        printk ("in <0x%.8x>\n", trace[i]);
    }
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
        void *trace[8];
        printk("Kernel panic : %s\n",buf);
        if (current)
        {
            printk ("Current process: %d\n", current->pid);
        }

        build_call_trace (trace, 4, get_ebp());
        print_call_trace (trace, 4);
    }
    else
    {
        early_printk ("Kernel panic : %s", buf);
    }
    while(1);
}




