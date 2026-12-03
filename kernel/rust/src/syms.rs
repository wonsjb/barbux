use core::ffi::{c_char, c_int};
use core::mem::size_of;
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{ebss, stext, Bmodule, BmoduleHeader, Symbol, BM_SYMTABLE_MAGIC};
use crate::list::{c_strcmp, list_head, list_init, list_insert_tail, list_tail, ListHead};
use crate::mm::kalloc::kalloc;

static mut SYMS_BY_ADDR: ListHead = ListHead::new();
static mut SYMS_FIRST_VA: u32 = 0;
static mut SYMS_LAST_VA: u32 = 0;
static mut N_SYMS: c_int = 0;

unsafe extern "C" fn symtable_module_init() {
    unsafe {
        list_init(&raw mut SYMS_BY_ADDR);
        N_SYMS = 0;
    }
}

unsafe extern "C" fn symtable_module_match(bh: *mut BmoduleHeader) -> c_int {
    unsafe {
        if (*bh).model == BM_SYMTABLE_MAGIC {
            1
        } else {
            0
        }
    }
}

unsafe fn syms_fetch(bm: *mut Bmodule) -> c_int {
    let mut count: c_int = 0;
    let mut start_found = false;
    let mut end_found = false;
    let mut s: *mut Symbol = ptr::null_mut();

    unsafe {
        let mut p = (*bm).addr as *const u8;
        let end_addr = (*bm).addr.wrapping_add((*(*bm).header).size);

        while !end_found && (p as usize as u32) < end_addr {
            if s.is_null() {
                s = kalloc(size_of::<Symbol>() as c_int) as *mut Symbol;
                if s.is_null() {
                    break;
                }
            }

            (*s).addr = ptr::read_unaligned(p as *const u32);
            p = p.add(size_of::<u32>());

            (*s).typ = *p as c_char;
            p = p.add(1);

            (*s).name = p as *const c_char;
            while *p != 0 {
                p = p.add(1);
            }
            p = p.add(1);

            let align_rem = (p as usize) % size_of::<u32>();
            if align_rem != 0 {
                p = p.add(size_of::<u32>() - align_rem);
            }

            if !start_found {
                if c_strcmp((*s).name, c"stext".as_ptr()) == 0 {
                    start_found = true;
                    list_insert_tail(&raw mut SYMS_BY_ADDR, &raw mut (*s).link);
                    count += 1;
                    s = ptr::null_mut();
                }
            } else {
                if c_strcmp((*s).name, c"ebss".as_ptr()) == 0 {
                    end_found = true;
                }
                list_insert_tail(&raw mut SYMS_BY_ADDR, &raw mut (*s).link);
                count += 1;
                s = ptr::null_mut();
            }
        }

        if !end_found {
            printk(c"syms_fetch(): warning: end symbol not found\n".as_ptr());
        }

        if count > 0 {
            let first = list_head(&raw const SYMS_BY_ADDR) as *mut Symbol;
            let last = list_tail(&raw const SYMS_BY_ADDR) as *mut Symbol;
            SYMS_FIRST_VA = (*first).addr;
            SYMS_LAST_VA = (*last).addr;
        }
    }

    count
}

unsafe extern "C" fn symtable_module_attach(bm: *mut Bmodule) -> c_int {
    unsafe {
        if N_SYMS > 0 {
            printk(c"symtable_module_attach(): kernel symtable already loaded!\n".as_ptr());
            return -1;
        }

        let cnt = syms_fetch(bm);
        if cnt < 0 {
            N_SYMS = 0;
            return -1;
        }
        N_SYMS = cnt;
        printk(c"Kernel symbol table loaded: %d symbols\n".as_ptr(), N_SYMS);
        0
    }
}

#[unsafe(no_mangle)]
pub static mut symtable_bmh: crate::ffi::BmoduleHandler = crate::ffi::BmoduleHandler {
    link: ListHead::new(),
    modules: ListHead::new(),
    init: Some(symtable_module_init),
    match_fn: Some(symtable_module_match),
    attach: Some(symtable_module_attach),
    detach: None,
    destroy: None,
};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn symbol_lookup_by_addr(va: u32) -> *mut Symbol {
    unsafe {
        if N_SYMS == 0 || va < SYMS_FIRST_VA {
            return ptr::null_mut();
        }

        let mut s = list_head(&raw const SYMS_BY_ADDR) as *mut Symbol;
        if s.is_null() {
            return ptr::null_mut();
        }
        let mut s2 = (*s).link.next as *mut Symbol;

        while !s2.is_null() && (*s2).addr <= va {
            s = s2;
            s2 = (*s).link.next as *mut Symbol;
        }

        s
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn symbol_in_kernel_range(va: u32) -> c_int {
    unsafe {
        let in_range = if N_SYMS == 0 {
            let start = (&raw const stext) as usize as u32;
            let end = (&raw const ebss) as usize as u32;
            va >= start && va <= end
        } else {
            va >= SYMS_FIRST_VA && va <= SYMS_LAST_VA
        };
        if in_range {
            1
        } else {
            0
        }
    }
}
