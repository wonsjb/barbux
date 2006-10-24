/* $Id: interrupt.c,v 1.15 2006/10/24 19:16:43 rmp91 Exp $ */

/*
 * interrupt.c
 *
 * Hardware interrupts (IRQs) handling
 * XXX: still contains arch-dep and arch-indep code
 */

#include <btypes.h>
#include <idt.h>
#include <process.h>
#include <interrupt.h>
#include <panic.h>
#include <pic.h>
#include <io.h>
#include <console.h>

#undef INTERRUPT_DEBUG


/* IRQ handlers entry points, defined in entry.S */
extern void irq_entry_0(void);
extern void irq_entry_1(void);
extern void irq_entry_2(void);
extern void irq_entry_3(void);
extern void irq_entry_4(void);
extern void irq_entry_5(void);
extern void irq_entry_6(void);
extern void irq_entry_7(void);
extern void irq_entry_8(void);
extern void irq_entry_9(void);
extern void irq_entry_10(void);
extern void irq_entry_11(void);
extern void irq_entry_12(void);
extern void irq_entry_13(void);
extern void irq_entry_14(void);
extern void irq_entry_15(void);
extern void irq_entry_16(void);
extern void irq_entry_17(void);
extern void irq_entry_18(void);
extern void irq_entry_19(void);
extern void irq_entry_20(void);
extern void irq_entry_21(void);
extern void irq_entry_22(void);
extern void irq_entry_23(void);
extern void irq_entry_24(void);
extern void irq_entry_25(void);
extern void irq_entry_26(void);
extern void irq_entry_27(void);
extern void irq_entry_28(void);
extern void irq_entry_29(void);
extern void irq_entry_30(void);
extern void irq_entry_31(void);

void (*irq_entries[32])(void)=
{
    irq_entry_0,
    irq_entry_1,
    irq_entry_2,
    irq_entry_3,
    irq_entry_4,
    irq_entry_5,
    irq_entry_6,
    irq_entry_7,
    irq_entry_8,
    irq_entry_9,
    irq_entry_10,
    irq_entry_11,
    irq_entry_12,
    irq_entry_13,
    irq_entry_14,
    irq_entry_15,
    irq_entry_16,
    irq_entry_17,
    irq_entry_18,
    irq_entry_19,
    irq_entry_20,
    irq_entry_21,
    irq_entry_22,
    irq_entry_23,
    irq_entry_24,
    irq_entry_25,
    irq_entry_26,
    irq_entry_27,
    irq_entry_28,
    irq_entry_29,
    irq_entry_30,
    irq_entry_31
};

void (*c_irq_entries[32])(unsigned int interrupt, struct process_context * ebb);

void init_interrupt()
{
    int i;
    int pic_base; 

    printk("Initialisation des interruptions\n");
    pic_base = pic_get_base();

    for(i=0; i<32; ++i)
    {
        c_irq_entries[i] = NULL;
        set_intr_gate(pic_base + i, irq_entries[i]);
    }
    sti();
}

void register_irq(unsigned int number, void (*callback)(unsigned int interrupt, struct process_context * context))
{
    c_irq_entries[number] = callback;
    pic_enable_interrupt(number);
#ifdef INTERRUPT_DEBUG
    printk("IRQ#%d handler at 0x%x\n", number, callback);
#endif
}

void irq_dispatcher(unsigned int number, struct process_context context)
{
#ifdef INTERRUPT_DEBUG
    printk_r("IRQ %d detected\n", number);
#endif
    if (c_irq_entries[number] == NULL)
    {
     //   printk("Spurious IRQ...\n");
    }
    else
    {
        c_irq_entries[number](number, &context);
    }
}

