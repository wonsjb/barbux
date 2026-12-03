use core::ffi::c_void;

use crate::arch::x86_32::entry::system_call;
use crate::arch::x86_32::{get_cr2, get_system_cr3, set_system_gate, set_trap_gate};
use crate::bkdb::print_call_trace;
use crate::drivers::console::{console_initialized, early_printk, printk, printk_r};
use crate::ffi::{EarlyTrapFrame, PrintFn, TrapFrame};
use crate::panic::panic;
use crate::process::process_exit;
use crate::scheduler::current;

unsafe extern "C" {
    fn trap_entry_0();
    fn trap_entry_1();
    fn trap_entry_2();
    fn trap_entry_3();
    fn trap_entry_4();
    fn trap_entry_5();
    fn trap_entry_6();
    fn trap_entry_7();
    fn trap_entry_8();
    fn trap_entry_9();
    fn trap_entry_10();
    fn trap_entry_11();
    fn trap_entry_12();
    fn trap_entry_13();
    fn trap_entry_14();
    fn trap_entry_16();
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn traps_init() {
    unsafe {
        set_trap_gate(0, trap_entry_0);
        set_trap_gate(1, trap_entry_1);
        set_trap_gate(2, trap_entry_2);
        set_trap_gate(3, trap_entry_3);
        set_trap_gate(4, trap_entry_4);
        set_trap_gate(5, trap_entry_5);
        set_trap_gate(6, trap_entry_6);
        set_trap_gate(7, trap_entry_7);
        set_trap_gate(8, trap_entry_8);
        set_trap_gate(9, trap_entry_9);
        set_trap_gate(10, trap_entry_10);
        set_trap_gate(11, trap_entry_11);
        set_trap_gate(12, trap_entry_12);
        set_trap_gate(13, trap_entry_13);
        set_trap_gate(14, trap_entry_14);
        set_trap_gate(16, trap_entry_16);

        set_system_gate(0x69, system_call);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn early_trap(tf: *mut EarlyTrapFrame) {
    unsafe {
        let printfn: PrintFn = if console_initialized != 0 {
            printk_r
        } else {
            early_printk
        };

        printfn(
            c"Fatal early trap %d at 0x%x:0x%x, code 0x%x\neax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\nesi 0x%x edi 0x%x ebp 0x%x\nds %x es %x fs %x gs %x\n".as_ptr(),
            (*tf).vector,
            (*tf).cs,
            (*tf).eip,
            (*tf).code,
            (*tf).eax,
            (*tf).ebx,
            (*tf).ecx,
            (*tf).edx,
            (*tf).esi,
            (*tf).edi,
            (*tf).ebp,
            (*tf).ds,
            (*tf).es,
            (*tf).fs,
            (*tf).gs,
        );

        print_call_trace((*tf).ebp as *mut c_void, printfn);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn divide_zero(tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        if ((*tf).cs & 3) == 3 {
            printk(c"PID %d killed: divide error\n".as_ptr(), (*current).pid);
            process_exit(current);
        } else {
            panic(c"division by zero in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn double_fault(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"double fault".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_fault(tf: *mut TrapFrame) {
    unsafe {
        let cr2 = get_cr2();
        get_system_cr3();

        if ((*tf).code & 0x4) != 0 {
            printk(
                c"PID %d killed: page fault at 0x%x:0x%.8x\n".as_ptr(),
                (*current).pid,
                (*tf).cs,
                (*tf).eip,
            );
            process_exit(current);
        } else {
            let reason = if ((*tf).code & 0x1) != 0 {
                c"page is read-only".as_ptr()
            } else {
                c"page not present".as_ptr()
            };
            printk(
                c"Page fault at 0x%.8x: access to 0x%.8x denied: %s\n".as_ptr(),
                (*tf).eip,
                cr2,
                reason,
            );
            panic(c"fatal page fault in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn general_protection(tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        if ((*tf).cs & 3) == 3 {
            printk(
                c"PID %d killed: general protection fault\n".as_ptr(),
                (*current).pid,
            );
            process_exit(current);
        } else {
            printk(
                c"General protection fault at 0x%.8x: 0x%x\n".as_ptr(),
                (*tf).eip,
                (*tf).code,
            );
            panic(c"fatal general protection fault in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn debug_exception(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Debug Exception".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn NMI_interrupt(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"NMI Interrupt".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn breakpoint_exception(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Breakpoint Exception".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn overflow_exception(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Overflow Exception".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn range_exceeded(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Range Exceeded".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn invalid_opcode(tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        if ((*tf).cs & 0x3) == 0x3 {
            printk(c"PID %d killed: invalid opcode\n".as_ptr(), (*current).pid);
            process_exit(current);
        } else {
            printk(c"Invalid opcode at 0x%.8x\n".as_ptr(), (*tf).eip);
            panic(c"fatal invalid opcode in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn device_not_available(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Device Not Available".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn segment_overrun(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Segment Overrun".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn invalid_TSS(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Invalid TSS".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn segment_not_present(tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        if ((*tf).cs & 0x3) == 0x3 {
            printk(
                c"PID %d killed: segment not present\n".as_ptr(),
                (*current).pid,
            );
            process_exit(current);
        } else {
            printk(
                c"Segment not present fault at 0x%.8x: 0x%x\n".as_ptr(),
                (*tf).eip,
                (*tf).code,
            );
            panic(c"fatal segment not present fault in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn stack_fault(tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        if ((*tf).cs & 0x3) == 0x3 {
            printk(c"PID %d killed: stack fault\n".as_ptr(), (*current).pid);
            process_exit(current);
        } else {
            printk(
                c"Stack fault at 0x%.8x: 0x%x\n".as_ptr(),
                (*tf).eip,
                (*tf).code,
            );
            panic(c"fatal stack fault in kernel mode".as_ptr());
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn floating_point_error(_tf: *mut TrapFrame) {
    unsafe {
        get_system_cr3();
        panic(c"Floating-Point Error".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn trap_frame_dump(tf: *mut TrapFrame) {
    unsafe {
        let printfn: PrintFn = if console_initialized != 0 {
            printk
        } else {
            early_printk
        };

        printfn(
            c"trap_frame at 0x%.8x\ncs:eip 0x%x:0x%x, code 0x%x\neax 0x%x ebx 0x%x ecx 0x%x edx 0x%x\nesi 0x%x edi 0x%x ebp 0x%x\nds %x es %x fs %x gs %x\n".as_ptr(),
            tf,
            (*tf).cs,
            (*tf).eip,
            (*tf).code,
            (*tf).eax,
            (*tf).ebx,
            (*tf).ecx,
            (*tf).edx,
            (*tf).esi,
            (*tf).edi,
            (*tf).ebp,
            (*tf).ds,
            (*tf).es,
            (*tf).fs,
            (*tf).gs,
        );
    }
}
