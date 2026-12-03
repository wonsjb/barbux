use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::ffi::{
    barbux_pg_dir_addr, c_ulong, Cr3Stack, DSection, SSection, Space, SpaceSections, PAGE_SIZE,
    PG_TABLE_US,
};
use crate::klib::mem::memset;
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::pagination::{page_alloc_any, page_alloc_flags, page_flush, page_free, page_map};
use crate::panic::panic;

static mut MAX_FREE: c_int = 0;
static mut FREE_STACK: *mut Cr3Stack = ptr::null_mut();

static mut PROC0_SPACE: Space = Space {
    max_section: 0,
    cur_section: 0,
    numprocess: 0,
    cr3place: 0,
    cr3: 0,
    phys_cr3: 0,
    phys_meminfo: 0,
    sections: SpaceSections {
        first: ptr::null_mut(),
    },
};

#[inline]
fn kernel_pg_dir() -> *mut *mut u32 {
    (&raw const barbux_pg_dir_addr) as *mut *mut u32
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_create_space(max_section: c_int) -> *mut Space {
    unsafe {
        let s = kalloc(size_of::<Space>() as c_int) as *mut Space;
        if s.is_null() {
            return ptr::null_mut();
        }

        if max_section > 0 {
            let d = kalloc(max_section * (size_of::<SSection>() as c_int)) as *mut SSection;
            if d.is_null() {
                kfree(s as *mut c_void);
                return ptr::null_mut();
            }
            (*s).sections.mem = d;
        } else if max_section == -1 {
            (*s).sections.first = ptr::null_mut();
        } else {
            kfree(s as *mut c_void);
            return ptr::null_mut();
        }

        (*s).max_section = max_section;
        (*s).cur_section = 0;
        (*s).phys_meminfo = 0;
        (*s).numprocess = 0;

        let flags = irq_disable();
        if !FREE_STACK.is_null() {
            let f = FREE_STACK;
            (*s).cr3place = (*FREE_STACK).cr3place;
            FREE_STACK = (*FREE_STACK).next;
            irq_restore(flags);
            kfree(f as *mut c_void);
        } else {
            (*s).cr3place = MAX_FREE;
            MAX_FREE += 1;
            irq_restore(flags);
        }

        let mut phys_cr3_ptr: *mut c_void = ptr::null_mut();
        let cr3_ptr = page_alloc_any(kernel_pg_dir(), &mut phys_cr3_ptr);
        (*s).cr3 = cr3_ptr as usize as c_ulong;
        (*s).phys_cr3 = phys_cr3_ptr as usize as c_ulong;
        if (*s).cr3 == 0 {
            panic(c"mm_create_space(): unable to alloc process page directory".as_ptr());
        }

        s
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_delete_space(uspace: *mut Space) -> c_int {
    unsafe {
        if uspace.is_null() || uspace == &raw mut PROC0_SPACE {
            return 0;
        }

        page_flush((*uspace).cr3 as *mut *mut u32);
        page_free(kernel_pg_dir(), (*uspace).cr3 as *mut c_void);

        if (*uspace).max_section > 0 && !(*uspace).sections.mem.is_null() {
            kfree((*uspace).sections.mem as *mut c_void);
        } else if (*uspace).max_section == -1 {
            let mut d = (*uspace).sections.first;
            while !d.is_null() {
                let next = (*d).next;
                kfree(d as *mut c_void);
                d = next;
            }
        }

        let f = kalloc(size_of::<Cr3Stack>() as c_int) as *mut Cr3Stack;
        if !f.is_null() {
            let flags = irq_disable();
            (*f).cr3place = (*uspace).cr3place;
            (*f).next = FREE_STACK;
            FREE_STACK = f;
            irq_restore(flags);
        }

        kfree(uspace as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_add_section(
    uspace: *mut Space,
    base: *mut c_void,
    size: c_int,
    shared: *mut c_void,
) -> c_int {
    let mut m: *mut c_void = ptr::null_mut();
    unsafe {
        if (*uspace).max_section > 0 {
            if (*uspace).cur_section >= (*uspace).max_section {
                return -1;
            }
            let cur = (*uspace).cur_section as usize;
            let mem = (*uspace).sections.mem;
            (*mem.add(cur)).base = base;
            (*mem.add(cur)).size = size;
            (*uspace).cur_section += 1;

            let mut i: c_int = 0;
            while i < size {
                let va = (base as usize).wrapping_add((i as usize) * PAGE_SIZE) as *mut c_void;
                if page_alloc_flags((*uspace).cr3 as *mut *mut u32, va, &mut m, PG_TABLE_US as c_int)
                    != 0
                {
                    return -1;
                } else if !shared.is_null() {
                    let sh =
                        (shared as usize).wrapping_add((i as usize) * PAGE_SIZE) as *mut c_void;
                    if page_map(kernel_pg_dir(), m, sh) != 0 {
                        panic(
                            c"mm_add_section(): unable to map allocated pages in kernel address space"
                                .as_ptr(),
                        );
                    }
                }
                i += 1;
            }
        } else {
            let d = kalloc(size_of::<DSection>() as c_int) as *mut DSection;
            if d.is_null() {
                return -1;
            }
            (*d).base = base;
            (*d).size = size;

            let mut sh_cur = shared as usize;
            let mut i: c_int = 0;
            while i < size {
                let va = (base as usize).wrapping_add((i as usize) * PAGE_SIZE) as *mut c_void;
                if page_alloc_flags((*uspace).cr3 as *mut *mut u32, va, &mut m, PG_TABLE_US as c_int)
                    != 0
                {
                    kfree(d as *mut c_void);
                    return -1;
                } else if !shared.is_null() {
                    if page_map(kernel_pg_dir(), m, sh_cur as *mut c_void) != 0 {
                        panic(
                            c"mm_add_section(): unable to map allocated pages in kernel address space"
                                .as_ptr(),
                        );
                    }
                    sh_cur = sh_cur.wrapping_add(0x1000);
                }
                i += 1;
            }
            (*d).next = (*uspace).sections.first;
            (*uspace).sections.first = d;
            (*uspace).cur_section += 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn mm_resize_section(
    _uspace: *mut Space,
    _base: *mut c_void,
    _increment: c_int,
) -> c_int {
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_remove_section(uspace: *mut Space, base: *mut c_void) -> c_int {
    unsafe {
        if (*uspace).max_section > 0 {
            let mem = (*uspace).sections.mem;
            let mut found: c_int = -1;
            let mut i: c_int = 0;
            while i < (*uspace).cur_section {
                if (*mem.add(i as usize)).base == base {
                    found = i;
                    break;
                }
                i += 1;
            }
            if found == -1 {
                return -1;
            }

            let f_idx = found as usize;
            let sec_base = (*mem.add(f_idx)).base;
            let sec_size = (*mem.add(f_idx)).size;
            let mut j: c_int = 0;
            while j < sec_size {
                let va = (sec_base as usize).wrapping_add((j as usize) * PAGE_SIZE) as *mut c_void;
                page_free((*uspace).cr3 as *mut *mut u32, va);
                j += 1;
            }

            let mut k = found;
            while k < (*uspace).cur_section - 1 {
                *mem.add(k as usize) = *mem.add((k + 1) as usize);
                k += 1;
            }
            (*uspace).cur_section -= 1;
            0
        } else {
            let mut d = (*uspace).sections.first;
            let mut prev: *mut DSection = ptr::null_mut();
            while !d.is_null() {
                if (*d).base != base {
                    prev = d;
                    d = (*d).next;
                } else {
                    let mut j: c_int = 0;
                    while j < (*d).size {
                        let va = ((*d).base as usize).wrapping_add((j as usize) * PAGE_SIZE)
                            as *mut c_void;
                        page_free((*uspace).cr3 as *mut *mut u32, va);
                        j += 1;
                    }
                    if prev.is_null() {
                        (*uspace).sections.first = (*d).next;
                    } else {
                        (*prev).next = (*d).next;
                    }
                    kfree(d as *mut c_void);
                    (*uspace).cur_section -= 1;
                    return 0;
                }
            }
            -1
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_number_of_section(uspace: *mut Space) -> c_int {
    unsafe { (*uspace).cur_section }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_base(uspace: *mut Space, n: c_int) -> *mut c_void {
    unsafe {
        if n >= (*uspace).cur_section {
            return ptr::null_mut();
        }
        if (*uspace).max_section > 0 {
            (*(*uspace).sections.mem.add(n as usize)).base
        } else {
            let mut count = (*uspace).cur_section - n - 1;
            let mut d = (*uspace).sections.first;
            while !d.is_null() {
                if count == 0 {
                    return (*d).base;
                }
                count -= 1;
                d = (*d).next;
            }
            ptr::null_mut()
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_size(uspace: *mut Space, base: *mut c_void) -> c_int {
    unsafe {
        if (*uspace).max_section > 0 {
            let mem = (*uspace).sections.mem;
            let mut found: c_int = -1;
            let mut i: c_int = 0;
            while i < (*uspace).cur_section {
                if (*mem.add(i as usize)).base == base {
                    found = i;
                    break;
                }
                i += 1;
            }
            if found == -1 {
                return -1;
            }
            (*mem.add(found as usize)).size
        } else {
            let mut d = (*uspace).sections.first;
            while !d.is_null() {
                if (*d).base == base {
                    return (*d).size;
                }
                d = (*d).next;
            }
            -1
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mm_copy(_uspace: *mut Space, _numprocess: c_int) -> *mut Space {
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_numprocess(uspace: *mut Space) -> c_int {
    unsafe { (*uspace).numprocess }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_cr3(uspace: *mut Space) -> c_ulong {
    unsafe { (*uspace).cr3 }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_phys_cr3(uspace: *mut Space) -> c_ulong {
    unsafe { (*uspace).phys_cr3 }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_get_phys_meminfo(uspace: *mut Space) -> c_ulong {
    unsafe { (*uspace).phys_meminfo }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_proc0_space() -> *mut Space {
    unsafe {
        let sp = &raw mut PROC0_SPACE;
        memset(sp as *mut c_void, 0, size_of::<Space>());
        (*sp).max_section = -1;
        (*sp).cr3 = (&raw const barbux_pg_dir_addr) as usize as c_ulong;
        (*sp).phys_cr3 = (&raw const barbux_pg_dir_addr) as usize as c_ulong;
        sp
    }
}
