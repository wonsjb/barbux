use core::ffi::{c_int, c_uint};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::interrupt::register_irq;
use crate::arch::x86_32::{irq_disable, irq_restore, ltr, outb, outb_p};
use crate::drivers::console::printk;
use crate::drivers::pic::pic_ack_interrupt;
use crate::ffi::{
    c_ulong, piletss_end, tss_systeme, Process, TrapFrame, HZ, KERNEL_DS, RUNNING, SLEEPING,
    UNINTERRUPTIBLE,
};
use crate::panic::panic;
use crate::process::{proc0, proc0_init, reaper_init};

const LATCH: u16 = (1_193_180 / HZ) as u16;

unsafe extern "C" {
    pub fn kschedule();
}

#[unsafe(no_mangle)]
pub static mut self_sleep: c_int = 0;

#[unsafe(no_mangle)]
pub static mut scheduling: c_int = 0;

#[unsafe(no_mangle)]
pub static mut jiffies: c_ulong = 0;

#[unsafe(no_mangle)]
pub static mut current: *mut Process = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut reschedule: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn schedule() -> *mut Process {
    let mut new_cycle = false;

    unsafe {
        loop {
            let mut p = (*proc0).suiv;
            let mut n_running = 0;

            while p != proc0 {
                if (*p).state == RUNNING {
                    n_running += 1;
                    if (*p).ttl > 0 {
                        break;
                    }
                }
                p = (*p).suiv;
            }

            if p == proc0 && n_running > 0 && !new_cycle {
                let mut q = (*proc0).suiv;
                while q != proc0 {
                    (*q).ttl = (*q).priority;
                    q = (*q).suiv;
                }
                new_cycle = true;
                continue;
            }

            if (*p).state != RUNNING {
                printk(
                    c"schedule(): selected PID %d, state %d, ttl %d\n".as_ptr(),
                    (*p).pid,
                    (*p).state,
                    (*p).ttl,
                );
                printk(c"schedule(): process list:\n".as_ptr());
                let mut d = proc0;
                loop {
                    printk(
                        c"schedule(): pid %d, state %d, ttl %d\n".as_ptr(),
                        (*d).pid,
                        (*d).state,
                        (*d).ttl,
                    );
                    d = (*d).suiv;
                    if d == proc0 {
                        break;
                    }
                }
                panic(c"schedule() selected a non runnable process!".as_ptr());
            }

            reschedule = 0;
            return p;
        }
    }
}

unsafe fn init_timer() {
    unsafe {
        outb_p(0x36, 0x43);
        outb_p((LATCH & 0xff) as u8, 0x40);
        outb((LATCH >> 8) as u8, 0x40);
    }
}

unsafe fn init_tss() {
    unsafe {
        let piletss_end_addr = (&raw const piletss_end) as usize as c_int;
        tss_systeme.esp0 = piletss_end_addr - 5 * (size_of::<c_int>() as c_int);
        tss_systeme.ss0 = KERNEL_DS as i16;
        ltr(0x30);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_scheduling() {
    unsafe {
        init_tss();
        proc0_init();
        reaper_init();
        init_timer();
        register_irq(0, Some(timer_interrupt));
    }
}

unsafe fn update_timeouts() {
    unsafe {
        let flags = irq_disable();
        let now = ptr::read_volatile(&raw const jiffies);
        let mut p = (*proc0).suiv;

        while p != proc0 {
            if ((*p).state == SLEEPING || (*p).state == UNINTERRUPTIBLE)
                && (*p).tts > 0
                && (now.wrapping_sub((*p).tts) as i32) >= 0
            {
                (*p).state = RUNNING;
                (*p).timeout = 1;
                (*p).tts = 0;
            }
            p = (*p).suiv;
        }

        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn timer_interrupt(irq: c_uint, tf: *mut TrapFrame) {
    unsafe {
        let cur_j = ptr::read_volatile(&raw const jiffies).wrapping_add(1);
        ptr::write_volatile(&raw mut jiffies, cur_j);

        if !current.is_null() {
            if ((*tf).cs & 0x3) == 0x3 {
                (*current).utime = (*current).utime.wrapping_add(1);
            } else {
                (*current).stime = (*current).stime.wrapping_add(1);
            }

            if current != proc0 {
                (*current).ttl -= 1;
            }

            if (*current).ttl <= 0 {
                reschedule = 1;
            }
        }

        pic_ack_interrupt(irq);

        if !proc0.is_null() {
            update_timeouts();
        }
    }
}
