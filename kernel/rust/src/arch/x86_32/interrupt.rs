use core::ffi::c_uint;

use crate::arch::x86_32::{get_cr3, get_system_cr3, set_cr3, set_intr_gate, sti};
use crate::drivers::console::printk;
use crate::drivers::pic::{pic_enable_interrupt, pic_get_base};
use crate::ffi::{barbux_pg_dir_addr, TrapFrame};

pub type IrqCallback = unsafe extern "C" fn(c_uint, *mut TrapFrame);

unsafe extern "C" {
    fn irq_entry_0();
    fn irq_entry_1();
    fn irq_entry_2();
    fn irq_entry_3();
    fn irq_entry_4();
    fn irq_entry_5();
    fn irq_entry_6();
    fn irq_entry_7();
    fn irq_entry_8();
    fn irq_entry_9();
    fn irq_entry_10();
    fn irq_entry_11();
    fn irq_entry_12();
    fn irq_entry_13();
    fn irq_entry_14();
    fn irq_entry_15();
    fn irq_entry_16();
    fn irq_entry_17();
    fn irq_entry_18();
    fn irq_entry_19();
    fn irq_entry_20();
    fn irq_entry_21();
    fn irq_entry_22();
    fn irq_entry_23();
    fn irq_entry_24();
    fn irq_entry_25();
    fn irq_entry_26();
    fn irq_entry_27();
    fn irq_entry_28();
    fn irq_entry_29();
    fn irq_entry_30();
    fn irq_entry_31();
}

#[unsafe(no_mangle)]
pub static mut irq_entries: [unsafe extern "C" fn(); 32] = [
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
    irq_entry_31,
];

#[unsafe(no_mangle)]
pub static mut c_irq_entries: [Option<IrqCallback>; 32] = [None; 32];

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_interrupt() {
    unsafe {
        printk(c"Initialisation des interruptions\n".as_ptr());
        let pic_base = pic_get_base() as usize;

        let mut i = 0;
        while i < 32 {
            c_irq_entries[i] = None;
            set_intr_gate(pic_base + i, irq_entries[i]);
            i += 1;
        }
        sti();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn register_irq(number: c_uint, callback: Option<IrqCallback>) {
    unsafe {
        if (number as usize) < 32 {
            c_irq_entries[number as usize] = callback;
            pic_enable_interrupt(number);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn irq_dispatcher(number: c_uint, tf: *mut TrapFrame) {
    unsafe {
        let old_cr3 = get_cr3();
        let sys_cr3 = (&raw const barbux_pg_dir_addr) as usize as u32;

        if old_cr3 != sys_cr3 {
            get_system_cr3();
        }

        if (number as usize) < 32 {
            if let Some(cb) = c_irq_entries[number as usize] {
                cb(number, tf);
            }
        }

        if old_cr3 != sys_cr3 {
            set_cr3(old_cr3);
        }
    }
}
