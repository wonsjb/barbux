/* $Id: interrupt.c,v 1.13 2006/10/20 16:50:18 barbux Exp $ */

#include <process.h>
#include <io.h>
#include <console.h>
#ifndef BVM
#include <mem.h>
#endif
#include <btypes.h>
#include <paging.h>
#include <interrupt.h>
#include <panic.h>
#include <pic.h>
#include <bkdb.h>

#undef INTERRUPT_DEBUG

#define _set_gate(gate_addr,type,dpl,addr) \
    __asm__ __volatile__ ("movw %%dx,%%ax\n\t" \
                          "movw %2,%%dx\n\t" \
                          "movl %%eax,%0\n\t" \
                          "movl %%edx,%1" \
                          :"=m" (*((long *) (gate_addr))), \
                          "=m" (*(1+(long *) (gate_addr))) \
                          :"i" ((short) (0x8000+(dpl<<13)+(type<<8))), \
                          "d" ((char *) (addr)),"a" (0x10 << 16) \
                          :"ebx","ecx")

#define set_intr_gate(n,addr) \
    _set_gate(&idt[n],14,0,addr)

#define set_trap_gate(n,addr) \
    _set_gate(&idt[n],15,0,addr)

#define set_system_gate(n,addr) \
    _set_gate(&idt[n],15,3,addr)

#define set_call_gate(a,addr) \
    _set_gate(a,12,3,addr)

typedef struct desc_struct {
    unsigned long a,b;
} desc_table[256];

void soft_entry_0();
void soft_entry_1();
void soft_entry_2();
void soft_entry_3();
void soft_entry_4();
void soft_entry_5();
void soft_entry_6();
void soft_entry_7();
void soft_entry_8();
void soft_entry_9();
void soft_entry_10();
void soft_entry_11();
void soft_entry_12();
void soft_entry_13();
void soft_entry_14();
void soft_entry_15();
void soft_entry_16();
void soft_entry_17();
void soft_entry_18();
void soft_entry_19();
void soft_entry_20();
void soft_entry_21();
void soft_entry_22();
void soft_entry_23();
void soft_entry_24();
void soft_entry_25();
void soft_entry_26();
void soft_entry_27();
void soft_entry_28();
void soft_entry_29();
void soft_entry_30();
void soft_entry_31();

void hard_entry_0();
void hard_entry_1();
void hard_entry_2();
void hard_entry_3();
void hard_entry_4();
void hard_entry_5();
void hard_entry_6();
void hard_entry_7();
void hard_entry_8();
void hard_entry_9();
void hard_entry_10();
void hard_entry_11();
void hard_entry_12();
void hard_entry_13();
void hard_entry_14();
void hard_entry_15();
void hard_entry_16();
void hard_entry_17();
void hard_entry_18();
void hard_entry_19();
void hard_entry_20();
void hard_entry_21();
void hard_entry_22();
void hard_entry_23();
void hard_entry_24();
void hard_entry_25();
void hard_entry_26();
void hard_entry_27();
void hard_entry_28();
void hard_entry_29();
void hard_entry_30();
void hard_entry_31();



void (*soft_entries[32])()=
{
    soft_entry_0,
    soft_entry_1,
    soft_entry_2,
    soft_entry_3,
    soft_entry_4,
    soft_entry_5,
    soft_entry_6,
    soft_entry_7,
    soft_entry_8,
    soft_entry_9,
    soft_entry_10,
    soft_entry_11,
    soft_entry_12,
    soft_entry_13,
    soft_entry_14,
    soft_entry_15,
    soft_entry_16,
    soft_entry_17,
    soft_entry_18,
    soft_entry_19,
    soft_entry_20,
    soft_entry_21,
    soft_entry_22,
    soft_entry_23,
    soft_entry_24,
    soft_entry_25,
    soft_entry_26,
    soft_entry_27,
    soft_entry_28,
    soft_entry_29,
    soft_entry_30,
    soft_entry_31
};

void (*hard_entries[32])()=
{
    hard_entry_0,
    hard_entry_1,
    hard_entry_2,
    hard_entry_3,
    hard_entry_4,
    hard_entry_5,
    hard_entry_6,
    hard_entry_7,
    hard_entry_8,
    hard_entry_9,
    hard_entry_10,
    hard_entry_11,
    hard_entry_12,
    hard_entry_13,
    hard_entry_14,
    hard_entry_15,
    hard_entry_16,
    hard_entry_17,
    hard_entry_18,
    hard_entry_19,
    hard_entry_20,
    hard_entry_21,
    hard_entry_22,
    hard_entry_23,
    hard_entry_24,
    hard_entry_25,
    hard_entry_26,
    hard_entry_27,
    hard_entry_28,
    hard_entry_29,
    hard_entry_30,
    hard_entry_31
};

void (*c_soft_entries[32])(void * addr,unsigned long code,struct process_context * ebb);
void (*c_hard_entries[32])(unsigned int interrupt, struct process_context * ebb);

extern desc_table idt;

struct task_gate
{
    short reserved;
    short tss;
    char reserverd2;
    unsigned type:5;
    unsigned dpl:2;
    unsigned p:1;
    short reserved3;
};

struct interrupt_gate
{
    short offset1;
    short segment;
    unsigned reserved:5;
    unsigned type:3;
    unsigned type2:3;
    unsigned d:1;
    unsigned type3:1;
    unsigned dpl:2;
    unsigned p:1;
    short offset2;
};

struct trap_gate
{
    short offset1;
    short segment;
    unsigned reserved:5;
    unsigned type:3;
    unsigned type2:3;
    unsigned d:1;
    unsigned type3:1;
    unsigned dpl:2;
    unsigned p:1;
    short offset2;
};


struct locate_idt
{
    short limite;
    int base;
};

void * getpile(int sexe)
{
    void * aPile = &sexe ;
    return aPile;
}


void init_task_gate(struct task_gate * gate)
{
    gate->type=0x5;
}

void init_interrupt_gate(struct interrupt_gate * gate)
{
    gate->type=0x0;
    gate->type2=0x6;
    gate->type3=0;
}

void init_trap_gate(struct interrupt_gate * gate)
{
    gate->type=0x0;
    gate->type2=0x7;
    gate->type3=0;
}




void do_divide_zero(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    printk("Divide by zero process number %d killed\n",current->pid);
    affiche_process(context);

    current->state=MORT;
    current->ttl=0;

    reschedule = 1;
    return;
}


void do_double_fault(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Double faute");
}

void do_page_fault(void * addr,unsigned long code,struct process_context *context)
{
    get_system_cr3();
    printk("Page fault, process number %d killed\n",current->pid);
    printk("Process %s\n",(current->systeme==1)?"system":"user");
    printk("stack = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;
    affiche_process(context);
    printk ("Access address : 0x%x\n", addr);
    printk ("Error code: 0x%x\n", code);
    printk("Caused by %s\n",((code & 1)==1)?"a protection violation":"not present page");
    printk("Acces was : %s\n",((code & 2)==2)?"write":"read");
    printk("Acces in %s mode\n",((code & 4)==4)?"user":"superviser");
    printk("Fault %scaused by reserved bit\n",((code & 8)==8)?"":"not ");
    printk("Scheduler : %s\n",(scheduling==1)?"on":"off");
    if ((code & 4)==0) kernel_panic();
    reschedule = 1;
    return;
}

void do_pge(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    printk("Protection general error, process number %d killed\n",current->pid);
    printk("Error code : %d (0x%x)\n",code,code);
    printk("Processus %s\n",(current->systeme==1)?"system":"user");

    printk("stack = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;

    affiche_process(context);
    if((context->cs & 3)==0) kernel_panic();

    reschedule = 1;
    return;
}

void do_debug_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Debug Exception");
}

void do_NMI_interrupt(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("NMI Interrupt");
}

void do_breakpoint_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Breakpoint Exception");
}

void do_overflow_exception(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Overflow Exception");
}

void do_range_exceeded(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Range Exceeded");
}

void do_invalid_opcode(void * addr,unsigned long code,struct process_context *ebb)
{
    char * a;
    get_system_cr3();
    printk("Invalid opcode\n");
    affiche_process(ebb);
    a=(char*) ebb->eip;
    printk("%x %x %x %x %x %x %x %x %x %x\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9]);
    current->state=MORT;
    current->ttl=0;

    reschedule = 1;
    return;
}

void do_device_not_available(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Device Not Available");
}

void do_segment_overrun(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Segment Overrun");
}

void do_invalid_TSS(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Invalid TSS");
}

void do_segment_not_present(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Segment Not Present");
}

void do_stack_fault(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Stack Fault");
}

void do_floating_point_error(void * addr,unsigned long code,struct process_context * context)
{
    get_system_cr3();
    panic("Floating-Point Error");
}

void init_interrupt()
{
    printk("Initialisation des interruptions\n");

    int i;
    int pic_base = pic_get_base();
    for(i=0; i<32; ++i)
    {
        c_soft_entries[i]=NULL;
        c_hard_entries[i]=NULL;
        add_idt(i,soft_entries[i]);
        add_idt(pic_base + i,hard_entries[i]);
    }
    register_soft_interrupt(0,do_divide_zero);
    register_soft_interrupt(1,do_debug_exception);
    register_soft_interrupt(2,do_NMI_interrupt);
    register_soft_interrupt(3,do_breakpoint_exception);
    register_soft_interrupt(4,do_overflow_exception);
    register_soft_interrupt(5,do_range_exceeded);
    register_soft_interrupt(6,do_invalid_opcode);
    register_soft_interrupt(7,do_device_not_available);
    register_soft_interrupt(8,do_double_fault);
    register_soft_interrupt(9,do_segment_overrun);
    register_soft_interrupt(10,do_invalid_TSS);
    register_soft_interrupt(11,do_segment_not_present);
    register_soft_interrupt(12,do_stack_fault);
    register_soft_interrupt(13,do_pge);
    register_soft_interrupt(14,do_page_fault);
    register_soft_interrupt(16,do_floating_point_error);
    add_idt_user(0x69,&system_call);
    sti();
}


void register_soft_interrupt(unsigned int number, void (*callback)(void * addr,unsigned long code,struct process_context * context))
{
    c_soft_entries[number]=callback;
#ifdef INTERRUPT_DEBUG
    printk("Soft interrupt handlder %d at 0x%x (0x%x)\n",number, soft_entries[number], callback);
#endif
}

void register_hard_interrupt(unsigned int number, void (*callback)(unsigned int interrupt, struct process_context * context))
{
    pic_setup_interrupt(number);
    c_hard_entries[number]=callback;
#ifdef INTERRUPT_DEBUG
    printk("Hard interrupt handlder %d at 0x%x (0x%x)\n",number, soft_entries[number], callback);
#endif
}

void irq_soft_dispatcher(unsigned int number, void * addr,unsigned long code,struct process_context context)
{
#ifdef INTERRUPT_DEBUG
    printk_r("soft interrupt %d detected\n",number);
#endif
    if (c_soft_entries[number] == NULL)
    {
        printk("spurious soft interrupt...\n");
    }
    else
    {
        c_soft_entries[number](addr, code, &context);
    }
}

void irq_hard_dispatcher(unsigned int number, struct process_context context)
{
#ifdef INTERRUPT_DEBUG
    printk_r("hard interrupt %d detected\n",number);
#endif
    if (c_hard_entries[number] == NULL)
    {
     //   printk("spurious hard interrupt...\n");
    }
    else
    {
        c_hard_entries[number](number, &context);
    }
}

struct early_fault_frame {
	uint32_t cr2;
	uint32_t eax;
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
	uint32_t code;
	uint32_t eip;
	uint32_t cs;
	uint32_t eflags;
};

void early_fault(struct early_fault_frame *eff)
{
	int (*printfn)(const char *, ...);

	if (console_initialized)
		printfn = printk;
	else
		printfn = early_printk;

	/* Show faulting address and registers */
	printfn("Fatal early exception at 0x%x:0x%x, code 0x%x\n"
		"eax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\n"
		"esi 0x%x edi 0x%x ebp 0x%x cr2 0x%x\n"
		"ds %x es %x es %x fs %x\n",
		eff->cs, eff->eip, eff->code,
		eff->eax, eff->ebx, eff->ecx, eff->edx,
		eff->esi, eff->edi, eff->ebp, eff->cr2,
		eff->ds, eff->es, eff->fs, eff->gs);
	/* If CR2 is not 0, decompose the faulting address */
	if (eff->cr2)
	{
#ifdef PAGE_FAULT_DEBUG
		vaddr_t *entry;
#endif
	
		printfn("Possible faulting address (in CR2): 0x%x (dir %d, table %d, offset 0x%x)\n",
			eff->cr2, PAGE_DIR(eff->cr2), PAGE_TABLE(eff->cr2), PAGE_OFFSET(eff->cr2));
		printfn("Page fault reason: ");
		if ((eff->code & 1) == 0)
			printfn("page not present\n");
		else if ((eff->code & 8) == 1)
			printfn("reserved bit set to 1 in page directory\n");
		else
			printfn("forbidden %s access in %s mode\n",
				(eff->code & 2) ? "write" : "read",
				(eff->code & 3) ? "user": "supervisor");

#ifdef PAGE_FAULT_DEBUG
		/* Try a page table walk */
		entry = (vaddr_t *) pg_get_cr3();
		if (entry[PAGE_DIR(eff->cr2)] & 1) {
			entry = (vaddr_t *) PG_ENTRY_TO_ADDR(entry[PAGE_DIR(eff->cr2)]);
			printfn("Related page table entry at pa 0x%x: 0x%x\n",
				&entry[PAGE_TABLE(eff->cr2)],
				entry[PAGE_TABLE(eff->cr2)]);
		}
		else
			printfn("Related page directory not present\n");
#endif
	}
	/* Show stack */
	print_call_trace((void *) eff->ebp, printfn);
}

