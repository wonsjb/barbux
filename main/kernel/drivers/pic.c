#include <pic.h>
#include <io.h>
#include <panic.h>

#define BASE_8259A_1 0x20
#define BASE_8259A_2 0xA0
#define CONFIG_PORT_OFFSET 1

#define INIT_SEQUENCE 0x11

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
    cli();
    outb(INIT_SEQUENCE,BASE_8259A_1); // Send init sequence to 8259A-1
    pic_delay();
    outb(INIT_SEQUENCE,BASE_8259A_2); // Send init sequence to 8259A-2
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
    outb(MASK_ALL_INTER,BASE_8259A_2 + CONFIG_PORT_OFFSET); // Stop all interrupts
    pic_delay();
    outb(MASK_ALL_INTER,BASE_8259A_1 + CONFIG_PORT_OFFSET); // Stop all interrupts
    pic_delay();

}

// setup new interrupt
void pic_setup_interrupt(unsigned int number)
{
    unsigned short pic_adress;
    unsigned char local_mask;
    if (number<8)
    {
        pic_adress = BASE_8259A_1 + CONFIG_PORT_OFFSET;
        local_mask = 0x01 << number;
    }
    else if (number<16)
    {
        pic_adress = BASE_8259A_2 + CONFIG_PORT_OFFSET;
        local_mask = 0x01 << (number & 0x07);
    }
    else
    {
        panic("Cannot setup interrupt %d", number);
    }

    unsigned char current_mask = inb_p(pic_adress);
    outb(current_mask & (~local_mask),pic_adress);
}

