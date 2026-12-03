use core::ffi::{c_char, c_int};
use core::fmt::{self, Write};
use core::panic::PanicInfo;
use core::ptr;

use crate::arch::x86_32::{cli, get_system_cr3, hlt};
use crate::bkdb::print_call_trace;
use crate::drivers::console::{console_initialized, early_printk, printk_r};
use crate::klib::vsprintf::vsprintf;
use crate::scheduler::current;

unsafe fn panic_with_msg(msg: *const c_char) -> ! {
    unsafe {
        cli();
        get_system_cr3();

        if console_initialized != 0 {
            printk_r(c"Kernel panic : %s\n".as_ptr(), msg);
            if !current.is_null() {
                printk_r(c"Current process: %d\n".as_ptr(), (*current).pid);
            }
            print_call_trace(ptr::null_mut(), printk_r);
        } else {
            early_printk(c"Kernel panic : %s\n".as_ptr(), msg);
            print_call_trace(ptr::null_mut(), early_printk);
        }

        loop {
            hlt();
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kernel_panic() -> ! {
    unsafe {
        cli();
        get_system_cr3();
        if console_initialized != 0 {
            printk_r(c"\nKernel Panic".as_ptr());
        } else {
            early_printk(c"\nKernel Panic".as_ptr());
        }
        loop {
            hlt();
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn panic(fmt: *const c_char, args: ...) -> ! {
    let mut buf: [c_char; 512] = [0; 512];
    unsafe {
        vsprintf(buf.as_mut_ptr(), fmt, args);
        panic_with_msg(buf.as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn assert(
    file: *const c_char,
    line: c_int,
    func: *const c_char,
    cond: *const c_char,
) -> ! {
    unsafe {
        panic(
            c"kernel diagnostic assertion false: \"%s\" at %s:%d in %s".as_ptr(),
            cond,
            file,
            line,
            func,
        );
    }
}

struct BufWriter {
    buf: [u8; 512],
    pos: usize,
}

impl BufWriter {
    const fn new() -> Self {
        Self {
            buf: [0; 512],
            pos: 0,
        }
    }

    fn as_c_str(&mut self) -> *const c_char {
        let idx = if self.pos < self.buf.len() {
            self.pos
        } else {
            self.buf.len() - 1
        };
        self.buf[idx] = 0;
        self.buf.as_ptr() as *const c_char
    }
}

impl Write for BufWriter {
    fn write_str(&mut self, s: &str) -> fmt::Result {
        let bytes = s.as_bytes();
        let avail = (self.buf.len() - 1).saturating_sub(self.pos);
        let n = bytes.len().min(avail);
        self.buf[self.pos..self.pos + n].copy_from_slice(&bytes[..n]);
        self.pos += n;
        Ok(())
    }
}

#[panic_handler]
fn rust_panic_handler(info: &PanicInfo<'_>) -> ! {
    let mut writer = BufWriter::new();
    let _ = write!(writer, "{}", info);
    unsafe {
        panic_with_msg(writer.as_c_str());
    }
}
