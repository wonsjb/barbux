use core::ffi::{c_int, c_void};

use crate::ffi::{get_ebp, PrintFn, TrapFrame};
use crate::list::{c_strcmp, c_strncmp};
use crate::syms::{symbol_in_kernel_range, symbol_lookup_by_addr};

const MAX_TRACE_LEN: c_int = 32;
static mut CALL_TRACE_IN_PROGRESS: c_int = 0;

#[inline]
fn valid_kernel_ptr(ptr: *const u32) -> bool {
    let addr = ptr as usize as u32;
    addr >= 0x1000 && (addr & 0x3) == 0
}

unsafe fn do_print_call_trace(max_count: c_int, ebp: *mut c_void, printfn: PrintFn) {
    let mut i: c_int = 0;
    let mut p = ebp as *const u32;

    if !valid_kernel_ptr(p) {
        return;
    }

    unsafe {
        let mut eip = *p.add(1);

        while i < max_count {
            if symbol_in_kernel_range(eip) == 0 {
                break;
            }
            if !valid_kernel_ptr(p) {
                break;
            }

            let s = symbol_lookup_by_addr(eip);
            if s.is_null() {
                printfn(c"<unknown symbol> at 0x%.8x\n".as_ptr(), eip);
                let next_p = (*p) as *const u32;
                if !valid_kernel_ptr(next_p) || (next_p as usize) <= (p as usize) {
                    break;
                }
                p = next_p;
                eip = *p.add(1);
                i += 1;
                continue;
            }

            let name = (*s).name;
            if c_strncmp(name, c"irq_entry_".as_ptr(), 10) == 0 {
                printfn(c"<IRQ %s>\n".as_ptr(), name.add(10));
                let tf = (*p) as *const TrapFrame;
                if !valid_kernel_ptr(tf as *const u32) {
                    break;
                }
                p = (*tf).ebp as *const u32;
                eip = (*tf).eip;
            } else if c_strncmp(name, c"trap_entry_".as_ptr(), 11) == 0 {
                printfn(c"<Trap %s>\n".as_ptr(), name.add(11));
                let tf = (*p) as *const TrapFrame;
                if !valid_kernel_ptr(tf as *const u32) {
                    break;
                }
                p = (*tf).ebp as *const u32;
                eip = (*tf).eip;
            } else if c_strcmp(name, c"system_call".as_ptr()) == 0 {
                let tf = (*p) as *const TrapFrame;
                if !valid_kernel_ptr(tf as *const u32) {
                    break;
                }
                printfn(c"<System call %d>\n".as_ptr(), (*tf).eax);
                break;
            } else {
                printfn(
                    c"%s() at %s+0x%x\n".as_ptr(),
                    name,
                    name,
                    eip.wrapping_sub((*s).addr),
                );
                let next_p = (*p) as *const u32;
                if !valid_kernel_ptr(next_p) || (next_p as usize) <= (p as usize) {
                    break;
                }
                p = next_p;
                eip = *p.add(1);
            }

            i += 1;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn print_call_trace(ebp: *mut c_void, printfn: PrintFn) {
    unsafe {
        if CALL_TRACE_IN_PROGRESS == 1 {
            printfn(c"Faulted while building call trace, aborting...\n".as_ptr());
        } else {
            let mut cur_ebp = ebp;
            if cur_ebp.is_null() {
                cur_ebp = get_ebp();
            }
            CALL_TRACE_IN_PROGRESS = 1;
            do_print_call_trace(MAX_TRACE_LEN, cur_ebp, printfn);
            CALL_TRACE_IN_PROGRESS = 0;
        }
    }
}
