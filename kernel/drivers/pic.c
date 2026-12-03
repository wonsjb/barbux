/* $Id: pic.c,v 1.3 2006/10/24 19:16:43 rmp91 Exp $ */

/*
 * pic.c
 *
 * i8259 Programmable Interrupt Controller driver
 */
 

#include <pic.h>
#include <io.h>
#include <panic.h>
#include <interrupt.h>

#define BASE_8259A_1 0x20
#define BASE_8259A_2 0xA0
#define CONFIG_PORT_OFFSET 1

#define PIC_INIT_SEQUENCE 0x11
#define PIC_EOI_BASE 0x60

#define PIC_MASTER 0x04
#define PIC_SLAVE 0x02

#define MODE_8086 0x01

#define MASK_ALL_INTER 0xFF

// gives the interrupt pic base
int pic_get_base()
{
    return 0x20;
}

static void pic_delay()
{
    outb(0x11,0x80); // this should cause a delay
}

// initialise the pic
void pic_init()
{
    unsigned long flags = irq_disable();

    outb(PIC_INIT_SEQUENCE,BASE_8259A_1); // Send init sequence to 8259A-1
    pic_delay();
    outb(PIC_INIT_SEQUENCE,BASE_8259A_2); // Send init sequence to 8259A-2
    pic_delay();
    outb(0x20,BASE_8259A_1 + CONFIG_PORT_OFFSET); // start of hardware int's (0x20)
    pic_delay();
    outb(0x28,BASE_8259A_2 + CONFIG_PORT_OFFSET); // start of hardware int's 2 (0x28)
    pic_delay();
    outb(PIC_MASTER,BASE_8259A_1 + CONFIG_PORT_OFFSET); // 8259-1 is master
    pic_delay();
    outb(PIC_SLAVE,BASE_8259A_2 + CONFIG_PORT_OFFSET); // 8259-2 is slave
    pic_delay();
    outb(MODE_8086,BASE_8259A_1 + CONFIG_PORT_OFFSET); // 8086 mode for both
    pic_delay();
    outb(MODE_8086,BASE_8259A_2 + CONFIG_PORT_OFFSET); // 8086 mode for both
    pic_delay();
    outb(MASK_ALL_INTER,BASE_8259A_1 + CONFIG_PORT_OFFSET); // Stop all interrupts
    pic_delay();
    outb(MASK_ALL_INTER,BASE_8259A_2 + CONFIG_PORT_OFFSET); // Stop all interrupts

    irq_restore(flags);
}

/* Enable an hardware interrupt */
void pic_enable_interrupt(unsigned int number)
{
    unsigned short pic_address;
    unsigned char local_mask, current_mask;
    unsigned long flags;
    
    ASSERT(number < 16);
    
    flags = irq_disable();

    local_mask = 0x01 << (number & 0x07);
    pic_address = (number < 8) ? BASE_8259A_1 + CONFIG_PORT_OFFSET
                : BASE_8259A_2 + CONFIG_PORT_OFFSET;    


    current_mask = inb_p(pic_address);
    pic_delay();
    outb(current_mask & (~local_mask), pic_address);

    irq_restore(flags);
}

/* Disable an hardware interrupt */
void pic_disable_interrupt(unsigned int number)
{
    unsigned short pic_address;
    unsigned char local_mask, current_mask;
    unsigned long flags;

    ASSERT(number < 16);

    flags = irq_disable();

    local_mask = 0x01 << (number & 0x07);
    pic_address = (number < 8) ? BASE_8259A_1 + CONFIG_PORT_OFFSET
                : BASE_8259A_2 + CONFIG_PORT_OFFSET;    

    current_mask = inb_p(pic_address);
    pic_delay();
    outb(current_mask | local_mask, pic_address);

    irq_restore(flags);
}

/* Acknowledge an interrupt */
void pic_ack_interrupt(unsigned int number)
{
    unsigned long flags;

    ASSERT(number < 16);

    flags = irq_disable();

    if (number < 8) {
        inb(BASE_8259A_1 + CONFIG_PORT_OFFSET);
        outb(PIC_EOI_BASE + number, BASE_8259A_1);
    }
    else {
        inb(BASE_8259A_2 + CONFIG_PORT_OFFSET);
        outb(PIC_EOI_BASE + (number & 0x07), BASE_8259A_2);
        outb(PIC_EOI_BASE + PIC_SLAVE, BASE_8259A_1);
    }

    irq_restore(flags);
}

