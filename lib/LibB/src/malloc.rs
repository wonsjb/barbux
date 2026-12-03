use core::cmp::min;
use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::mem::{memcopy, page_alloc, page_free};
use crate::vsprintf::printf;

const START_ADDR: usize = 0x2000_0000;
const LIMIT: usize = 10_000_000;
const FREE: c_int = 0x1;

#[repr(C)]
struct MemHeader {
    previous: *mut MemHeader,
    next: *mut MemHeader,
    state: c_int,
}

static mut HEAP_TOP_PAGE: usize = START_ADDR;

unsafe fn map_heap_range(start_addr: usize, end_need: usize) -> bool {
    let mut pg = start_addr & 0xffff_f000;
    unsafe {
        while pg < end_need {
            let res = page_alloc(pg as *mut c_void) as usize;
            if res < 0x1000 && res != 2 {
                printf(
                    c"malloc() failure: page_alloc() returned %d\n".as_ptr(),
                    res as c_int,
                );
                return false;
            }
            if pg + 0x1000 > HEAP_TOP_PAGE {
                HEAP_TOP_PAGE = pg + 0x1000;
            }
            pg += 0x1000;
        }
    }
    true
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn malloc(mut size: usize) -> *mut c_void {
    if size == 0 {
        size = 4;
    }
    size = (size + 3) & !3usize;

    unsafe {
        let result = page_alloc(START_ADDR as *mut c_void) as usize;
        if result >= 0x1000 {
            let header = START_ADDR as *mut MemHeader;
            (*header).previous = ptr::null_mut();
            (*header).next = ptr::null_mut();
            (*header).state = FREE;
            if START_ADDR + 0x1000 > HEAP_TOP_PAGE {
                HEAP_TOP_PAGE = START_ADDR + 0x1000;
            }
        } else if result != 2 {
            printf(
                c"malloc() failure: page_alloc() returned %d\n".as_ptr(),
                result as c_int,
            );
            return ptr::null_mut();
        }

        let hdr_sz = size_of::<MemHeader>();
        let mut current = START_ADDR as *mut MemHeader;
        let mut p = 0;

        while p < LIMIT && !current.is_null() {
            if (*current).next.is_null() {
                let end_need = (current as usize) + 2 * hdr_sz + size;
                if !map_heap_range(current as usize, end_need) {
                    return ptr::null_mut();
                }
                let next = ((current as usize) + hdr_sz + size) as *mut MemHeader;
                (*current).next = next;
                (*next).previous = current;
                (*next).next = ptr::null_mut();
                (*next).state = FREE;
                (*current).state = 0;
                return ((current as usize) + hdr_sz) as *mut c_void;
            }

            if ((*current).state & FREE) != 0 {
                let libre = ((*current).next as usize) - (current as usize) - hdr_sz;
                if libre >= size {
                    let mut end_need = (current as usize) + 2 * hdr_sz + size;
                    let next_addr = (*current).next as usize;
                    if end_need > next_addr {
                        end_need = next_addr;
                    }
                    if !map_heap_range(current as usize, end_need) {
                        return ptr::null_mut();
                    }
                    if libre - size >= hdr_sz {
                        let inter = ((current as usize) + hdr_sz + size) as *mut MemHeader;
                        (*inter).previous = current;
                        (*inter).next = (*current).next;
                        (*(*current).next).previous = inter;
                        (*current).next = inter;
                        (*current).state = 0;
                        (*inter).state = FREE;
                    } else {
                        (*current).state = 0;
                    }
                    return ((current as usize) + hdr_sz) as *mut c_void;
                }
            }

            current = (*current).next;
            p += 1;
        }
    }
    ptr::null_mut()
}

unsafe fn taille_buffer(p: *mut c_void) -> usize {
    if p.is_null() {
        return 0;
    }
    let hdr_sz = size_of::<MemHeader>();
    unsafe {
        let addr = ((p as usize) - hdr_sz) as *mut MemHeader;
        if (*addr).next.is_null() {
            return 0;
        }
        ((*addr).next as usize) - (p as usize)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn free(p: *mut c_void) {
    if p.is_null() {
        return;
    }
    let hdr_sz = size_of::<MemHeader>();
    unsafe {
        let mut addr = ((p as usize) - hdr_sz) as *mut MemHeader;
        if (*addr).state == 0 {
            (*addr).state = FREE;
            let prec = (*addr).previous;
            let suiv = (*addr).next;

            if !prec.is_null() && ((*prec).state & FREE) != 0 {
                (*prec).next = suiv;
                if !suiv.is_null() {
                    (*suiv).previous = prec;
                }
                addr = prec;
            }

            let suiv2 = (*addr).next;
            if !suiv2.is_null() && ((*suiv2).state & FREE) != 0 {
                (*addr).next = (*suiv2).next;
                if !(*addr).next.is_null() {
                    (*(*addr).next).previous = addr;
                }
            }

            let min_byte = (addr as usize) + hdr_sz;
            let min_page = (min_byte + 0xfff) & 0xffff_f000;
            let max_page = if (*addr).next.is_null() {
                HEAP_TOP_PAGE
            } else {
                ((*addr).next as usize) & 0xffff_f000
            };

            let mut c = min_page;
            while c < max_page {
                page_free(c as *mut c_void);
                c += 0x1000;
            }

            if (*addr).next.is_null() && min_page < HEAP_TOP_PAGE {
                HEAP_TOP_PAGE = min_page;
            }
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn realloc(ptr: *mut c_void, taille: usize) -> *mut c_void {
    unsafe {
        if ptr.is_null() {
            return malloc(taille);
        }
        if taille == 0 {
            free(ptr);
            return ptr::null_mut();
        }
        let copy_len = min(taille, taille_buffer(ptr));
        let p = malloc(taille);
        if p.is_null() {
            return ptr::null_mut();
        }
        memcopy(p as *mut c_char, ptr as *const c_char, copy_len as c_int);
        free(ptr);
        p
    }
}
