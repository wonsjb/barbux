use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::ffi::{
    barbux_pg_dir_addr, HeapDesc, KallocHeader, HEAP_VIRT_ADDR, MAX_HEAP_SIZE, PAGE_MASK,
    PAGE_SIZE, PG_TABLE_ALLOC, PG_TABLE_ENTRIES,
};
use crate::klib::mem::{memset1, memset4};
use crate::mm::mem::minfo;
use crate::mm::pagination::{page_alloc, page_table_alloc, page_used, pages_add_flags};
use crate::panic::panic;

const KALLOC_HEADER_USED: c_int = 0x1;
const KALLOC_LOCK: c_int = 0x1;
const KALLOC_ZEROFILL: c_int = 0x2;

const HEAP_TABLES: c_int = ((MAX_HEAP_SIZE >> 22) & 0x3ff) as c_int;
const KALLOC_MIN_SIZE: c_int = 32;
const KALLOC_SIZE_PADDING: c_int = 4;
const KALLOC_SIZE_PADDING_MASK: u32 = 0xffff_fffc;
const KALLOC_SIZE_PADDING_MASK_INVERT: c_int = 0x0000_0003;

#[unsafe(no_mangle)]
pub static mut heap: HeapDesc = HeapDesc {
    start: ptr::null_mut(),
    end: ptr::null_mut(),
    size: 0,
    max_free_size: 0,
    mutex: ptr::null_mut(),
};

#[inline]
fn kernel_pg_dir() -> *mut *mut u32 {
    (&raw const barbux_pg_dir_addr) as *mut *mut u32
}

#[inline]
fn page_dir_idx(addr: u32) -> c_int {
    ((addr >> 22) & 0x3ff) as c_int
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kalloc_init() -> c_int {
    unsafe {
        let pg_dir = kernel_pg_dir();
        heap.start = HEAP_VIRT_ADDR as *mut KallocHeader;
        heap.size = PAGE_SIZE as u32;

        if page_alloc(pg_dir, heap.start as *mut c_void) != 0 {
            panic(c"kalloc_init(): unable to alloc first heap page!".as_ptr());
        }

        memset1(
            heap.start as *mut c_void,
            0,
            size_of::<KallocHeader>() as c_int,
        );
        minfo.heap_pages = 1;

        pages_add_flags(
            pg_dir,
            ((heap.start as u32) + (PAGE_SIZE as u32)) as *mut c_void,
            PG_TABLE_ALLOC as c_int,
            (PG_TABLE_ENTRIES - 1) as c_int,
        );

        let mut i: c_int = 1;
        let mut addr = HEAP_VIRT_ADDR.wrapping_add((PAGE_SIZE * PG_TABLE_ENTRIES) as u32);
        while i < HEAP_TABLES {
            page_table_alloc(pg_dir, i + page_dir_idx(HEAP_VIRT_ADDR));
            pages_add_flags(
                pg_dir,
                addr as *mut c_void,
                PG_TABLE_ALLOC as c_int,
                PG_TABLE_ENTRIES as c_int,
            );
            i += 1;
            addr = addr.wrapping_add((PAGE_SIZE * PG_TABLE_ENTRIES) as u32);
        }

        heap.end = heap.start;
        heap.max_free_size = 0;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kalloc(size: c_int) -> *mut c_void {
    unsafe { do_kalloc(size, KALLOC_LOCK) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kzalloc(size: c_int) -> *mut c_void {
    unsafe { do_kalloc(size, KALLOC_LOCK | KALLOC_ZEROFILL) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kalloc_mutex(size: c_int) -> *mut c_void {
    unsafe { do_kalloc(size, 0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kfree(addr: *mut c_void) {
    unsafe {
        do_kfree(addr, KALLOC_LOCK);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kfree_mutex(addr: *mut c_void) {
    unsafe {
        do_kfree(addr, 0);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_kalloc(mut size: c_int, flags: c_int) -> *mut c_void {
    if size <= 0 {
        return ptr::null_mut();
    }

    size += size_of::<KallocHeader>() as c_int;
    if size < KALLOC_MIN_SIZE {
        size = KALLOC_MIN_SIZE;
    }
    if (size & KALLOC_SIZE_PADDING_MASK_INVERT) != 0 {
        size = ((size as u32 & KALLOC_SIZE_PADDING_MASK) as c_int) + KALLOC_SIZE_PADDING;
    }

    unsafe {
        let irq_flags = irq_disable();
        let pg_dir = kernel_pg_dir();
        let mut kh: *mut KallocHeader;

        if (size as u32) > heap.max_free_size {
            kh = heap.end;
        } else {
            kh = heap.start;
            while !(*kh).next.is_null() {
                if ((*kh).flags & KALLOC_HEADER_USED) != 0 {
                    kh = (*kh).next;
                    continue;
                }

                let sz = (((*kh).next as u32) - (kh as u32)) as c_int;
                if sz < size {
                    kh = (*kh).next;
                    continue;
                }

                if sz > size + KALLOC_MIN_SIZE {
                    let kh2 = ((kh as u32) + (size as u32)) as *mut KallocHeader;
                    (*kh2).next = (*kh).next;
                    (*kh2).prev = kh;
                    (*(*kh2).next).prev = kh2;
                    (*kh).next = kh2;
                    (*kh2).flags = 0;
                } else {
                    size = sz;
                }

                (*kh).flags |= KALLOC_HEADER_USED;

                let payload = kh.add(1) as *mut c_void;
                if (flags & KALLOC_ZEROFILL) != 0 {
                    memset4(
                        payload,
                        0,
                        (size - (size_of::<KallocHeader>() as c_int)) >> 2,
                    );
                }

                irq_restore(irq_flags);
                return payload;
            }
        }

        let mut beg_page = (kh as u32) & PAGE_MASK;
        let end_page = (kh as u32)
            .wrapping_add(size as u32)
            .wrapping_add(size_of::<KallocHeader>() as u32)
            & PAGE_MASK;

        while beg_page < end_page {
            beg_page = beg_page.wrapping_add(PAGE_SIZE as u32);
            if page_used(pg_dir, beg_page as *mut c_void) != 0 {
                continue;
            }
            if page_alloc(pg_dir, beg_page as *mut c_void) != 0 {
                panic(c"do_kalloc(): unable to increase heap size".as_ptr());
            }
            minfo.heap_pages += 1;
        }

        let kh2 = ((kh as u32) + (size as u32)) as *mut KallocHeader;
        memset1(kh2 as *mut c_void, 0, size_of::<KallocHeader>() as c_int);

        (*kh2).prev = kh;
        (*kh).next = kh2;
        (*kh).flags |= KALLOC_HEADER_USED;
        heap.end = kh2;

        let payload = kh.add(1) as *mut c_void;
        if (flags & KALLOC_ZEROFILL) != 0 {
            memset4(
                payload,
                0,
                (size - (size_of::<KallocHeader>() as c_int)) >> 2,
            );
        }

        irq_restore(irq_flags);
        payload
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_kfree(addr: *mut c_void, _flags: c_int) {
    if addr.is_null() {
        return;
    }

    unsafe {
        let mut kh = ((addr as u32) - (size_of::<KallocHeader>() as u32)) as *mut KallocHeader;
        let irq_flags = irq_disable();

        if ((*kh).flags & KALLOC_HEADER_USED) == 0 {
            panic(c"do_kree(): memory area unused according to kalloc header".as_ptr());
        }

        (*kh).flags &= !KALLOC_HEADER_USED;

        let mut size = (((*kh).next as u32) - (kh as u32)) as c_int;

        if !(*kh).prev.is_null() && ((*(*kh).prev).flags & KALLOC_HEADER_USED) == 0 {
            size += ((kh as u32) - ((*kh).prev as u32)) as c_int;
            (*(*kh).prev).next = (*kh).next;
            if !(*kh).next.is_null() {
                (*(*kh).next).prev = (*kh).prev;
            }
            kh = (*kh).prev;
        }

        if !(*kh).next.is_null()
            && ((*(*kh).next).flags & KALLOC_HEADER_USED) == 0
            && !(*(*kh).next).next.is_null()
        {
            size += (((*(*kh).next).next as u32) - ((*kh).next as u32)) as c_int;
            (*kh).next = (*(*kh).next).next;
            (*(*kh).next).prev = kh;
        }

        if (size as u32) > heap.max_free_size {
            heap.max_free_size = size as u32;
        }

        irq_restore(irq_flags);
    }
}
