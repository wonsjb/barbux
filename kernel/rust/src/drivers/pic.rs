use core::ffi::{c_int, c_uint};

use crate::arch::x86_32::{inb, inb_p, irq_disable, irq_restore, outb};
use crate::panic::panic;

const BASE_8259A_1: u16 = 0x20;
const BASE_8259A_2: u16 = 0xA0;
const CONFIG_PORT_OFFSET: u16 = 1;

const PIC_INIT_SEQUENCE: u8 = 0x11;
const PIC_EOI_BASE: u8 = 0x60;

const PIC_MASTER: u8 = 0x04;
const PIC_SLAVE: u8 = 0x02;

const MODE_8086: u8 = 0x01;
const MASK_ALL_INTER: u8 = 0xFF;

#[unsafe(no_mangle)]
pub extern "C" fn pic_get_base() -> c_int {
    0x20
}

#[inline]
unsafe fn pic_delay() {
    unsafe {
        outb(0x11, 0x80);
    }
}

#[inline]
unsafe fn assert_irq_range(number: c_uint) {
    if number >= 16 {
        unsafe {
            panic(c"PIC IRQ number >= 16".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pic_init() {
    unsafe {
        let flags = irq_disable();

        outb(PIC_INIT_SEQUENCE, BASE_8259A_1);
        pic_delay();
        outb(PIC_INIT_SEQUENCE, BASE_8259A_2);
        pic_delay();
        outb(0x20, BASE_8259A_1 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(0x28, BASE_8259A_2 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(PIC_MASTER, BASE_8259A_1 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(PIC_SLAVE, BASE_8259A_2 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(MODE_8086, BASE_8259A_1 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(MODE_8086, BASE_8259A_2 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(MASK_ALL_INTER, BASE_8259A_1 + CONFIG_PORT_OFFSET);
        pic_delay();
        outb(MASK_ALL_INTER, BASE_8259A_2 + CONFIG_PORT_OFFSET);

        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pic_enable_interrupt(number: c_uint) {
    unsafe {
        assert_irq_range(number);
        let flags = irq_disable();

        let local_mask = 0x01u8 << (number & 0x07);
        let pic_address = if number < 8 {
            BASE_8259A_1 + CONFIG_PORT_OFFSET
        } else {
            BASE_8259A_2 + CONFIG_PORT_OFFSET
        };

        let current_mask = inb_p(pic_address);
        pic_delay();
        outb(current_mask & !local_mask, pic_address);

        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pic_disable_interrupt(number: c_uint) {
    unsafe {
        assert_irq_range(number);
        let flags = irq_disable();

        let local_mask = 0x01u8 << (number & 0x07);
        let pic_address = if number < 8 {
            BASE_8259A_1 + CONFIG_PORT_OFFSET
        } else {
            BASE_8259A_2 + CONFIG_PORT_OFFSET
        };

        let current_mask = inb_p(pic_address);
        pic_delay();
        outb(current_mask | local_mask, pic_address);

        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pic_ack_interrupt(number: c_uint) {
    unsafe {
        assert_irq_range(number);
        let flags = irq_disable();

        if number < 8 {
            let _ = inb(BASE_8259A_1 + CONFIG_PORT_OFFSET);
            outb(PIC_EOI_BASE + (number as u8), BASE_8259A_1);
        } else {
            let _ = inb(BASE_8259A_2 + CONFIG_PORT_OFFSET);
            outb(PIC_EOI_BASE + ((number & 0x07) as u8), BASE_8259A_2);
            outb(PIC_EOI_BASE + PIC_SLAVE, BASE_8259A_1);
        }

        irq_restore(flags);
    }
}
