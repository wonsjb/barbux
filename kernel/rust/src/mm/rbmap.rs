use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::ffi::{
    barbux_pg_dir_addr, dynam_ram_offset_addr, ram_bitmap_entry0_addr, E820_RAM, PAGE_MASK,
    PAGE_SIZE, PAGE_SIZE_LOG,
};
use crate::klib::mem::{memset1, memset4};
use crate::mm::mem::minfo;
use crate::mm::pagination::{page_addr, page_map_any, page_unmap};
use crate::panic::panic;

const MAX_PAGES: usize = 1 << 20;
const RAM_BITMAP_ENTRY_SIZE: usize = PAGE_SIZE;
const RAM_BITMAP_ENTRY_SIZE_LOG: u32 = PAGE_SIZE_LOG;
const RAM_BITMAP_PAGES_PER_ENTRY: usize = RAM_BITMAP_ENTRY_SIZE / size_of::<u8>();
const RAM_BITMAP_IDX_ENTRIES: usize = MAX_PAGES / RAM_BITMAP_PAGES_PER_ENTRY;

static mut RBMAP: [*mut u8; RAM_BITMAP_IDX_ENTRIES] = [ptr::null_mut(); RAM_BITMAP_IDX_ENTRIES];
static mut NEXT_PAGE: *mut c_void = ptr::null_mut();

#[inline]
fn ram_bitmap_entry0() -> u32 {
    (&raw const ram_bitmap_entry0_addr) as usize as u32
}

#[inline]
fn dynamic_ram_offset() -> u32 {
    (&raw const dynam_ram_offset_addr) as usize as u32
}

#[inline]
fn kernel_pg_dir() -> *mut *mut u32 {
    (&raw const barbux_pg_dir_addr) as *mut *mut u32
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_init() {
    unsafe {
        memset4(
            (&raw mut RBMAP) as *mut c_void,
            0,
            RAM_BITMAP_IDX_ENTRIES as c_int,
        );

        let entry0 = ram_bitmap_entry0();
        RBMAP[0] = entry0 as *mut u8;

        memset4(entry0 as *mut c_void, 0, (PAGE_SIZE >> 2) as c_int);

        memset1(
            RBMAP[0] as *mut c_void,
            0xff,
            (dynamic_ram_offset() / (RAM_BITMAP_PAGES_PER_ENTRY as u32)) as c_int,
        );
        minfo.used_pages = dynamic_ram_offset() / (PAGE_SIZE as u32);

        NEXT_PAGE = rbmap_find_free_page();
        rbmap_page_alloc(NEXT_PAGE);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_page_addr(
    page: *mut c_void,
    entry: *mut c_int,
    offset: *mut c_int,
) {
    let mut addr = (page as u32) >> PAGE_SIZE_LOG;
    unsafe {
        if !offset.is_null() {
            *offset = (addr & ((RAM_BITMAP_PAGES_PER_ENTRY - 1) as u32)) as c_int;
        }
        addr >>= RAM_BITMAP_ENTRY_SIZE_LOG;
        if !entry.is_null() {
            *entry = (addr & ((RAM_BITMAP_IDX_ENTRIES - 1) as u32)) as c_int;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_is_free(page: *mut c_void) -> c_int {
    let mut entry: c_int = 0;
    let mut offset: c_int = 0;
    unsafe {
        rbmap_page_addr(page, &mut entry, &mut offset);
        let p = RBMAP[entry as usize];
        if p.is_null() || *p.add(offset as usize) == 0 {
            1
        } else {
            0
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_is_empty_entry(id: c_int) -> c_int {
    unsafe {
        let entry_ptr = RBMAP[id as usize];
        if entry_ptr.is_null() {
            return 1;
        }
        let p = entry_ptr as *const u32;
        let words = RAM_BITMAP_ENTRY_SIZE / 4;
        let mut i = 0;
        while i < words {
            if *p.add(i) != 0 {
                return 0;
            }
            i += 1;
        }
        1
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_page_alloc(page: *mut c_void) {
    let mut entry: c_int = 0;
    let mut offset: c_int = 0;
    unsafe {
        rbmap_page_addr(page, &mut entry, &mut offset);
        let p = if RBMAP[entry as usize].is_null() {
            rbmap_entry_alloc(entry)
        } else {
            RBMAP[entry as usize]
        };

        if *p.add(offset as usize) != 0 {
            panic(c"rbmap_page_alloc(): trying to allocate used page".as_ptr());
        }

        *p.add(offset as usize) = 1;
        minfo.used_pages += 1;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_page_free(page: *mut c_void) {
    let mut entry: c_int = 0;
    let mut offset: c_int = 0;
    unsafe {
        if (page as u32) < dynamic_ram_offset() {
            panic(c"bmap_page_free(): attempting to free staticaly allocated page!".as_ptr());
        }

        rbmap_page_addr(page, &mut entry, &mut offset);

        let p = RBMAP[entry as usize];
        if *p.add(offset as usize) == 0 {
            panic(c"rbmap_page_free(): attempting to free free page".as_ptr());
        }

        *p.add(offset as usize) -= 1;

        if *p.add(offset as usize) == 0 {
            minfo.used_pages -= 1;
            if entry != 0 && rbmap_is_empty_entry(entry) != 0 {
                rbmap_entry_free(entry);
            }
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_entry_alloc(id: c_int) -> *mut u8 {
    unsafe {
        if !RBMAP[id as usize].is_null() {
            panic(c"rbmap_entry_alloc(): trying to realloc allocated entry!".as_ptr());
        }

        let new_entry = page_map_any(kernel_pg_dir(), NEXT_PAGE) as *mut u8;
        if new_entry.is_null() {
            panic(c"rbmap_entry_alloc(): out of virtual memory!".as_ptr());
        }
        memset4(new_entry as *mut c_void, 0, (PAGE_SIZE >> 2) as c_int);

        RBMAP[id as usize] = new_entry;

        NEXT_PAGE = rbmap_find_free_page();
        if !NEXT_PAGE.is_null() {
            rbmap_alloc(NEXT_PAGE);
        }

        new_entry
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_entry_free(id: c_int) {
    unsafe {
        if id == 0 {
            panic(c"rbmap_entry_free(): trying to free static entry #0!".as_ptr());
        }

        if RBMAP[id as usize].is_null() {
            panic(c"rbmap_entry_free(): attempting to free free entry!".as_ptr());
        }

        let virt = RBMAP[id as usize] as *mut c_void;
        let phys = page_addr(kernel_pg_dir(), virt);
        RBMAP[id as usize] = ptr::null_mut();
        page_unmap(kernel_pg_dir(), virt);
        rbmap_page_free(phys);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_page_check(page: *mut c_void) -> c_int {
    let page_u = page as u32;
    unsafe {
        let max_addr = minfo
            .lowmem
            .wrapping_add(minfo.highmem)
            .wrapping_mul(1024)
            .wrapping_sub(PAGE_SIZE as u32);

        if page_u < dynamic_ram_offset() || page_u > max_addr {
            return 0;
        }

        let mut i = 0;
        while i < minfo.map.n_entries {
            let entry = &minfo.map.entries[i as usize];
            i += 1;

            let beg64 = entry.start;
            let mut end64 = beg64.wrapping_add(entry.size);
            if beg64 >= 0x1_0000_0000 {
                continue;
            }
            if end64 > 0xFFFF_F000 {
                end64 = 0xFFFF_F000;
            }

            let mut beg = beg64 as u32;
            let mut end = end64 as u32;

            beg = beg.wrapping_add((PAGE_SIZE as u32) - 1) & PAGE_MASK;
            end &= PAGE_MASK;

            if end <= beg || beg > page_u || (end - (PAGE_SIZE as u32)) < page_u {
                continue;
            }

            return (entry.typ == E820_RAM) as c_int;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_find_free_page() -> *mut c_void {
    unsafe {
        let dyn_off = dynamic_ram_offset();
        let mut i = 0;
        while i < minfo.map.n_entries {
            let entry = &minfo.map.entries[i as usize];
            i += 1;

            if entry.typ != E820_RAM {
                continue;
            }

            let beg64 = entry.start;
            let mut end64 = beg64.wrapping_add(entry.size);
            if beg64 >= 0x1_0000_0000 || end64 < (dyn_off as u64) {
                continue;
            }
            if end64 > 0xFFFF_F000 {
                end64 = 0xFFFF_F000;
            }

            let mut beg = beg64 as u32;
            let mut end = end64 as u32;

            if beg < dyn_off {
                beg = dyn_off;
            }

            beg = beg.wrapping_add((PAGE_SIZE as u32) - 1) & PAGE_MASK;
            end &= PAGE_MASK;

            while beg < end {
                let p = beg as *mut c_void;
                if rbmap_is_free(p) != 0 {
                    return p;
                }
                beg += PAGE_SIZE as u32;
            }
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_alloc(page: *mut c_void) -> c_int {
    let mut ret: c_int = 0;
    unsafe {
        let flags = irq_disable();
        if rbmap_page_check(page) == 0 || rbmap_is_free(page) == 0 {
            ret = -1;
        } else {
            rbmap_page_alloc(page);
        }
        irq_restore(flags);
    }
    ret
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_free(page: *mut c_void) {
    unsafe {
        let flags = irq_disable();
        if rbmap_page_check(page) == 0 {
            panic(c"rbmap_free(): trying to free unusable page!".as_ptr());
        }
        if rbmap_is_free(page) != 0 {
            panic(c"rbmap_free(): attempting to free free page!".as_ptr());
        }
        rbmap_page_free(page);
        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_alloc_any() -> *mut c_void {
    let mut phys_page: *mut c_void = ptr::null_mut();
    unsafe {
        let flags = irq_disable();
        while phys_page.is_null() {
            phys_page = rbmap_find_free_page();
            if phys_page.is_null() {
                panic(c"rbmap_alloc_any(): no more physical page available".as_ptr());
            }
            if rbmap_alloc(phys_page) != 0 {
                phys_page = ptr::null_mut();
            }
        }
        irq_restore(flags);
    }
    phys_page
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_share(page: *mut c_void) -> c_int {
    let mut entry: c_int = 0;
    let mut offset: c_int = 0;
    unsafe {
        let flags = irq_disable();
        rbmap_page_addr(page, &mut entry, &mut offset);
        let p = RBMAP[entry as usize];
        if p.is_null() || *p.add(offset as usize) == 0 {
            irq_restore(flags);
            return -1;
        }
        *p.add(offset as usize) += 1;
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn rbmap_unshare(page: *mut c_void) -> c_int {
    let mut entry: c_int = 0;
    let mut offset: c_int = 0;
    unsafe {
        let flags = irq_disable();
        rbmap_page_addr(page, &mut entry, &mut offset);
        let p = RBMAP[entry as usize];
        if p.is_null() || *p.add(offset as usize) == 0 {
            irq_restore(flags);
            return -1;
        }
        *p.add(offset as usize) -= 1;
        if *p.add(offset as usize) == 0 {
            minfo.used_pages -= 1;
            if entry != 0 && rbmap_is_empty_entry(entry) != 0 {
                rbmap_entry_free(entry);
            }
        }
        irq_restore(flags);
    }
    0
}
