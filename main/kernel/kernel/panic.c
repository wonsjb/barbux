
#include <console.h>
#include <panic.h>
#include <process.h>
#include <debug.h>

void kernel_panic()
{
    printk("\nKernel Panic");
    for(;;);
}

void print_call_trace (void **trace, int count)
{
    int i;

    printk ("Call trace:\n");

    for (i = 0; i < count; i++)
        printk ("in <0x%.8x>\n", trace[i]);
}


void panic(char * s)
{
    if (console_initialized) {
	void *trace[8];
    	printk("Kernel panic : %s\n",s);
	if (current)
	    printk ("Current process: %d\n", current->pid);

	build_call_trace (trace, 4, get_ebp());
	print_call_trace (trace, 4);
    }
    else
	early_printk ("Kernel panic : %s", s);
    for(;;);
}




