use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{get_cr3, irq_disable, irq_restore};
use crate::ffi::{
    barbux_pg_dir_addr, barbux_pg_map_cache, barbux_pg_table0_addr, dynam_ram_offset_addr,
    MultibootInfo, E820_RAM, PAGE_MASK, PAGE_SIZE, PAGE_SIZE_LOG, PG_DIR_ENTRIES, PG_DIR_PRESENT,
    PG_DIR_RW, PG_DIR_US, PG_MAP_CACHE_ADDR, PG_MAP_CACHE_DIR, PG_TABLE_ADDR, PG_TABLE_ALLOC,
    PG_TABLE_CACHE, PG_TABLE_ENTRIES, PG_TABLE_PRESENT, PG_TABLE_RW,
};
use crate::klib::mem::memset4;
use crate::klib::vsprintf::sprintf;
use crate::mm::asm::{
    flush_all_tlb, pg_table_linear_and, pg_table_linear_fill, pg_table_linear_or,
};
use crate::mm::mem::{e820_map_init, minfo};
use crate::mm::rbmap::{
    rbmap_alloc, rbmap_alloc_any, rbmap_free, rbmap_init, rbmap_is_free, rbmap_share,
    rbmap_unshare,
};
use crate::panic::panic;

#[unsafe(no_mangle)]
pub static mut flush_tlb: Option<unsafe extern "C" fn(*mut c_void)> = None;

static mut LAST_MAPPED_PAGE: *mut u32 = ptr::null_mut();
static mut PAGE_MAP_CACHE: *mut u32 = ptr::null_mut();

#[inline]
pub fn kernel_pg_dir() -> *mut *mut u32 {
    (&raw const barbux_pg_dir_addr) as *mut *mut u32
}

#[inline]
fn kernel_pg_table0() -> *mut u32 {
    (&raw const barbux_pg_table0_addr) as *mut u32
}

#[inline]
fn kernel_pg_map_cache() -> *mut u32 {
    (&raw const barbux_pg_map_cache) as *mut u32
}

#[inline]
fn dynamic_ram_offset() -> u32 {
    (&raw const dynam_ram_offset_addr) as usize as u32
}

#[inline]
fn kernel_id_pages() -> c_int {
    (dynamic_ram_offset() / (PAGE_SIZE as u32)) as c_int
}

#[inline]
unsafe fn pg_get_cr3() -> *mut *mut u32 {
    unsafe { get_cr3() as *mut *mut u32 }
}

#[inline]
fn page_dir(p: *const c_void) -> usize {
    (((p as u32) >> 22) & 0x3ff) as usize
}

#[inline]
fn page_table(p: *const c_void) -> usize {
    (((p as u32) >> 12) & 0x3ff) as usize
}

#[inline]
fn page_addr_from(dir: usize, table: usize) -> u32 {
    ((dir as u32) << 22) | ((table as u32) << 12)
}

#[inline]
fn pg_entry_to_addr(e: u32) -> u32 {
    e & 0xffff_f000
}

#[inline]
unsafe fn page_zerofill(p: *mut c_void) {
    unsafe {
        memset4(p, 0, (PAGE_SIZE >> 2) as c_int);
    }
}

#[inline]
unsafe fn call_flush_tlb(page: *mut c_void) {
    unsafe {
        if let Some(f) = flush_tlb {
            f(page);
        }
    }
}

unsafe extern "C" fn flush_all_tlb_cb(_page: *mut c_void) {
    unsafe {
        flush_all_tlb();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_add_flags(pg_dir: *mut *mut u32, page: *mut c_void, flags: c_int) {
    unsafe {
        let irq_flags = irq_disable();
        let entry = *pg_dir.add(page_dir(page)) as u32;
        if (entry & PG_DIR_PRESENT) == 0 {
            panic(
                c"page_add_flags(): trying to modify attributes of page with no associated page table"
                    .as_ptr(),
            );
        }
        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(entry) as *mut c_void) as *mut u32;
        *p.add(page_table(page)) |= flags as u32;
        call_flush_tlb(page);
        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pages_add_flags(
    pg_dir: *mut *mut u32,
    start_page: *mut c_void,
    flags: c_int,
    count: c_int,
) {
    unsafe {
        let irq_flags = irq_disable();
        let entry = *pg_dir.add(page_dir(start_page)) as u32;
        if (entry & PG_DIR_PRESENT) == 0 {
            panic(
                c"pages_add_flags(): trying to modify attributes of pages with no associated page table"
                    .as_ptr(),
            );
        }
        if page_table(start_page) + (count as usize) > PG_TABLE_ENTRIES {
            panic(c"pages_add_flags(): repeat count will take us out of page table".as_ptr());
        }
        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(entry) as *mut c_void) as *mut u32;
        pg_table_linear_or(p.add(page_table(start_page)), flags as u32, count);
        flush_all_tlb();
        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_rm_flags(pg_dir: *mut *mut u32, page: *mut c_void, flags: c_int) {
    unsafe {
        let irq_flags = irq_disable();
        let entry = *pg_dir.add(page_dir(page)) as u32;
        if (entry & PG_DIR_PRESENT) == 0 {
            panic(
                c"page_rm_flags(): trying to modify attributes of page with no associated page table"
                    .as_ptr(),
            );
        }
        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(entry) as *mut c_void) as *mut u32;
        *p.add(page_table(page)) &= !(flags as u32);
        call_flush_tlb(page);
        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn pages_rm_flags(
    pg_dir: *mut *mut u32,
    start_page: *mut c_void,
    flags: c_int,
    count: c_int,
) {
    unsafe {
        let irq_flags = irq_disable();
        let entry = *pg_dir.add(page_dir(start_page)) as u32;
        if (entry & PG_DIR_PRESENT) == 0 {
            panic(
                c"pages_rm_flags(): trying to modify attributes of pages with no associated page table"
                    .as_ptr(),
            );
        }
        if page_table(start_page) + (count as usize) > PG_TABLE_ENTRIES {
            panic(c"pages_rm_flags(): repeat count will take us out of page table".as_ptr());
        }
        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(entry) as *mut c_void) as *mut u32;
        pg_table_linear_and(p.add(page_table(start_page)), !(flags as u32), count);
        flush_all_tlb();
        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_table_alloc(pg_dir: *mut *mut u32, table: c_int) {
    let mut phys_addr: *mut c_void = ptr::null_mut();
    unsafe {
        let irq_flags = irq_disable();
        let slot = pg_dir.add(table as usize) as *mut u32;
        if (*slot & PG_DIR_PRESENT) != 0 {
            panic(c"page_table_alloc(): trying to realloc present table".as_ptr());
        }

        let entry = page_alloc_any(pg_get_cr3(), &mut phys_addr);
        page_zerofill(entry);

        *slot = ((phys_addr as u32) & PAGE_MASK) | PG_DIR_RW | PG_DIR_US | PG_DIR_PRESENT;

        flush_all_tlb();
        page_unmap(pg_get_cr3(), entry);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_table_free(pg_dir: *mut *mut u32, table: c_int) {
    unsafe {
        let irq_flags = irq_disable();
        let slot = pg_dir.add(table as usize) as *mut u32;
        if (*slot & PG_DIR_PRESENT) == 0 {
            panic(c"page_table_free(): trying to free non-present page table".as_ptr());
        }
        if page_table_empty(pg_dir, table) == 0 {
            panic(c"page_table_free(): trying to free non-empty page table".as_ptr());
        }

        let page = pg_entry_to_addr(*slot) as *mut c_void;
        *slot &= !PG_DIR_PRESENT;

        flush_all_tlb();
        rbmap_free(page);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_table_empty(pg_dir: *mut *mut u32, table: c_int) -> c_int {
    let mut empty: c_int = 1;
    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *pg_dir.add(table as usize) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            irq_restore(irq_flags);
            return 1;
        }

        let page = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
        let mut i = 0;
        while i < PG_TABLE_ENTRIES {
            if (*page.add(i) & PG_TABLE_PRESENT) != 0 {
                empty = 0;
                break;
            }
            i += 1;
        }

        page_unmap(pg_get_cr3(), page as *mut c_void);
        irq_restore(irq_flags);
    }
    empty
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_link(
    pg_dir: *mut *mut u32,
    phys_page: *mut c_void,
    virt_page: *mut c_void,
    flags: c_int,
) -> c_int {
    let table = page_dir(virt_page) as c_int;
    unsafe {
        let irq_flags = irq_disable();
        let mut dir_entry = *pg_dir.add(table as usize) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            page_table_alloc(pg_dir, table);
            dir_entry = *pg_dir.add(table as usize) as u32;
        }

        let page = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void);
        let p = (page as *mut u32).add(page_table(virt_page));

        *p &= !PG_TABLE_ALLOC;
        if (*p & PG_TABLE_PRESENT) != 0 {
            page_unmap(pg_get_cr3(), page);
            irq_restore(irq_flags);
            return -1;
        }

        *p = ((phys_page as u32) & PG_TABLE_ADDR)
            | PG_TABLE_RW
            | (flags as u32)
            | PG_TABLE_PRESENT;
        call_flush_tlb(virt_page);

        page_unmap(pg_get_cr3(), page);
        irq_restore(irq_flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_find_free(pg_dir: *mut *mut u32) -> *mut c_void {
    unsafe {
        let irq_flags = irq_disable();

        let mut i = 0;
        while i < PG_DIR_ENTRIES {
            let dir_entry = *pg_dir.add(i) as u32;
            if (dir_entry & PG_DIR_PRESENT) == 0 {
                i += 1;
                continue;
            }

            let page = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void);
            let p = page as *mut u32;
            let mut j = 0;
            while j < PG_TABLE_ENTRIES {
                let entry = *p.add(j);
                if (entry & PG_TABLE_PRESENT) != 0 || (entry & PG_TABLE_ALLOC) != 0 {
                    j += 1;
                    continue;
                }
                *p.add(j) |= PG_TABLE_ALLOC;
                let res = page_addr_from(i, j) as *mut c_void;
                page_unmap(pg_get_cr3(), page);
                irq_restore(irq_flags);
                return res;
            }
            page_unmap(pg_get_cr3(), page);
            i += 1;
        }

        let mut i = 0;
        while i < PG_DIR_ENTRIES {
            if ((*pg_dir.add(i) as u32) & PG_DIR_PRESENT) != 0 {
                i += 1;
                continue;
            }

            page_table_alloc(pg_dir, i as c_int);
            let dir_entry = *pg_dir.add(i) as u32;
            let page = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void);
            let p = page as *mut u32;
            *p |= PG_TABLE_ALLOC;
            let res = page_addr_from(i, 0) as *mut c_void;
            page_unmap(pg_get_cr3(), page);
            irq_restore(irq_flags);
            return res;
        }

        irq_restore(irq_flags);
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_bits(pg_dir: *mut *mut u32, page: *mut c_void, mask: c_int) -> c_int {
    let mut used: c_int = 0;
    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *pg_dir.add(page_dir(page)) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            irq_restore(irq_flags);
            return 0;
        }

        let pg = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void);
        let p = pg as *const u32;
        if (*p.add(page_table(page)) & (mask as u32)) != 0 {
            used = 1;
        }

        page_unmap(pg_get_cr3(), pg);
        irq_restore(irq_flags);
    }
    used
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_used(pg_dir: *mut *mut u32, page: *mut c_void) -> c_int {
    unsafe { page_bits(pg_dir, page, PG_TABLE_PRESENT as c_int) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_dump(pg_dir: *mut *mut u32, page: *mut c_void, str_buf: *mut c_char) {
    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *pg_dir.add(page_dir(page)) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            panic(c"page_dump(): associated page table is empty".as_ptr());
        }

        let pg = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void);
        let p = pg as *const u32;
        let pt_idx = page_table(page);

        sprintf(
            str_buf,
            c"Page address 0x%.8x, Directory at 0x%.8x, Table #%d, Entry %d, Addr: 0x%.8x Value: 0x%.8x"
                .as_ptr(),
            page as u32,
            pg_dir as u32,
            page_dir(page) as c_int,
            pt_idx as c_int,
            p.add(pt_idx) as u32,
            *p.add(pt_idx),
        );

        page_unmap(pg_get_cr3(), pg);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_addr(pg_dir: *mut *mut u32, page: *mut c_void) -> *mut c_void {
    if (page as u32) < dynamic_ram_offset() {
        return page;
    }

    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *pg_dir.add(page_dir(page)) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            panic(c"page_addr(): trying to get address of non present page (empty l2 entry)".as_ptr());
        }

        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
        let pte = *p.add(page_table(page));
        if (pte & PG_TABLE_PRESENT) == 0 {
            panic(c"page_addr(): trying to get address of non present page (empty l1 entry)".as_ptr());
        }

        let phys_page = (pte & PG_TABLE_ADDR) as *mut c_void;
        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
        phys_page
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_free(pg_dir: *mut *mut u32, page: *mut c_void) {
    unsafe {
        let irq_flags = irq_disable();
        if page_used(pg_dir, page) == 0 {
            panic(c"page_free(): trying to free free page".as_ptr());
        }

        let dir_entry = *pg_dir.add(page_dir(page)) as u32;
        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
        let slot = p.add(page_table(page));
        let phys_page = (*slot & PG_TABLE_ADDR) as *mut c_void;

        *slot &= !PG_TABLE_PRESENT;
        call_flush_tlb(page);
        rbmap_free(phys_page);

        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc(pg_dir: *mut *mut u32, virt_page: *mut c_void) -> c_int {
    unsafe { page_alloc_flags(pg_dir, virt_page, ptr::null_mut(), 0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc2(
    pg_dir: *mut *mut u32,
    virt_page: *mut c_void,
    phys_page: *mut *mut c_void,
) -> c_int {
    unsafe { page_alloc_flags(pg_dir, virt_page, phys_page, 0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc_flags(
    pg_dir: *mut *mut u32,
    virt_page: *mut c_void,
    phys_page: *mut *mut c_void,
    flags: c_int,
) -> c_int {
    unsafe {
        let irq_flags = irq_disable();
        if page_bits(pg_dir, virt_page, PG_TABLE_PRESENT as c_int) != 0 {
            irq_restore(irq_flags);
            return -1;
        }

        let page = rbmap_alloc_any();
        if page_link(pg_dir, page, virt_page, flags) != 0 {
            rbmap_free(page);
            irq_restore(irq_flags);
            return -1;
        }

        if !phys_page.is_null() {
            *phys_page = page;
        }

        irq_restore(irq_flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc_any(
    pg_dir: *mut *mut u32,
    phys_page: *mut *mut c_void,
) -> *mut c_void {
    unsafe { page_alloc_any_flags(pg_dir, phys_page, 0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_alloc_any_flags(
    pg_dir: *mut *mut u32,
    phys_page: *mut *mut c_void,
    flags: c_int,
) -> *mut c_void {
    let mut virt_page: *mut c_void = ptr::null_mut();
    unsafe {
        let irq_flags = irq_disable();
        let new_phys_page = rbmap_alloc_any();

        while virt_page.is_null() {
            virt_page = page_find_free(pg_dir);
            if virt_page.is_null() {
                panic(c"page_alloc_any(): no more virtual addresses available".as_ptr());
            }
            if page_link(pg_dir, new_phys_page, virt_page, flags) != 0 {
                virt_page = ptr::null_mut();
            }
        }

        if !phys_page.is_null() {
            *phys_page = new_phys_page;
        }

        irq_restore(irq_flags);
    }
    virt_page
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_id_alloc(pg_dir: *mut *mut u32) -> *mut c_void {
    unsafe {
        let irq_flags = irq_disable();
        let mut i = 0;
        while i < minfo.map.n_entries {
            let entry = &minfo.map.entries[i as usize];
            i += 1;

            if entry.typ != E820_RAM {
                continue;
            }

            let beg64 = entry.start;
            let mut end64 = beg64.wrapping_add(entry.size);
            if beg64 >= 0x1_0000_0000 {
                continue;
            }
            if end64 > 0xFFFF_F000 {
                end64 = 0xFFFF_F000;
            }

            let mut beg = (beg64 as u32).wrapping_add((PAGE_SIZE as u32) - 1) & PAGE_MASK;
            let end = (end64 as u32) & PAGE_MASK;

            while beg < end {
                let p = beg as *mut c_void;
                if rbmap_is_free(p) != 0 && page_used(pg_dir, p) == 0 && rbmap_alloc(p) == 0 {
                    if page_link(pg_dir, p, p, 0) == 0 {
                        irq_restore(irq_flags);
                        return p;
                    } else {
                        rbmap_free(p);
                    }
                }
                beg += PAGE_SIZE as u32;
            }
        }

        irq_restore(irq_flags);
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_share(
    src_pg_dir: *mut *mut u32,
    src_page: *mut c_void,
    dest_pg_dir: *mut *mut u32,
    dest_page: *mut c_void,
) -> c_int {
    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *src_pg_dir.add(page_dir(src_page)) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            panic(c"page_share(): trying to share non-existent virtual page".as_ptr());
        }

        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
        let pte = *p.add(page_table(src_page));
        if (pte & PG_TABLE_PRESENT) == 0 {
            panic(c"page_share(): trying to share non-existent virtual page".as_ptr());
        }

        let phys_page = pg_entry_to_addr(pte) as *mut c_void;
        if rbmap_share(phys_page) != 0 {
            panic(c"page_share(): trying to share non-allocated physical page".as_ptr());
        }

        if page_link(dest_pg_dir, phys_page, dest_page, 0) != 0 {
            rbmap_unshare(phys_page);
            page_unmap(pg_get_cr3(), p as *mut c_void);
            irq_restore(irq_flags);
            return -1;
        }

        page_rm_flags(src_pg_dir, src_page, PG_TABLE_RW as c_int);
        page_rm_flags(dest_pg_dir, dest_page, PG_TABLE_RW as c_int);

        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_share_any(
    src_pg_dir: *mut *mut u32,
    src_page: *mut c_void,
    dest_pg_dir: *mut *mut u32,
) -> *mut c_void {
    let mut dest_page: *mut c_void = ptr::null_mut();
    unsafe {
        let irq_flags = irq_disable();
        let dir_entry = *src_pg_dir.add(page_dir(src_page)) as u32;
        if (dir_entry & PG_DIR_PRESENT) == 0 {
            panic(c"page_share(): trying to share non-existent virtual page".as_ptr());
        }

        let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
        let pte = *p.add(page_table(src_page));
        if (pte & PG_TABLE_PRESENT) == 0 {
            panic(c"page_share(): trying to share non-existent virtual page".as_ptr());
        }

        let phys_page = pg_entry_to_addr(pte) as *mut c_void;
        if rbmap_share(phys_page) != 0 {
            panic(c"page_share(): trying to share non-allocated physical page".as_ptr());
        }

        while dest_page.is_null() {
            dest_page = page_find_free(dest_pg_dir);
            if dest_page.is_null() {
                panic(c"page_share_any(): no more virtual addresses available".as_ptr());
            }
            if page_link(dest_pg_dir, phys_page, dest_page, 0) != 0 {
                dest_page = ptr::null_mut();
            }
        }

        page_rm_flags(src_pg_dir, src_page, PG_TABLE_RW as c_int);
        page_rm_flags(dest_pg_dir, dest_page, PG_TABLE_RW as c_int);

        page_unmap(pg_get_cr3(), p as *mut c_void);
        irq_restore(irq_flags);
    }
    dest_page
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_unshare(pg_dir: *mut *mut u32, page: *mut c_void) {
    unsafe {
        let irq_flags = irq_disable();
        let phys_page = page_addr(pg_dir, page);
        page_unmap(pg_dir, page);
        rbmap_unshare(phys_page);
        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_map(
    pg_dir: *mut *mut u32,
    phys_page: *mut c_void,
    virt_page: *mut c_void,
) -> c_int {
    unsafe { page_link(pg_dir, phys_page, virt_page, 0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_map_any(_pg_dir: *mut *mut u32, page: *mut c_void) -> *mut c_void {
    if (page as u32) < dynamic_ram_offset() {
        return page;
    }

    let mut virt_page = PG_MAP_CACHE_ADDR;
    unsafe {
        let irq_flags = irq_disable();
        let cache = PAGE_MAP_CACHE;
        let mut p: *mut u32 = ptr::null_mut();

        if LAST_MAPPED_PAGE.is_null() {
            p = cache;
            *p = 0;
        } else {
            let last_idx = ((LAST_MAPPED_PAGE as usize) - (cache as usize)) / size_of::<u32>();
            let e = (page as u32) | PG_TABLE_CACHE | PG_TABLE_RW | PG_TABLE_PRESENT;
            let mask = PG_TABLE_ADDR | PG_TABLE_CACHE | PG_TABLE_RW | PG_TABLE_PRESENT;
            let mut free: *mut u32 = ptr::null_mut();
            let mut hit = false;

            for idx in (0..=last_idx).rev() {
                let q = cache.add(idx);
                let val = *q;
                if (val & mask) == e {
                    virt_page += (idx as u32) << PAGE_SIZE_LOG;
                    p = q;
                    hit = true;
                    break;
                } else if free.is_null() && (val & PG_TABLE_PRESENT) == 0 {
                    free = q;
                }
            }

            if !hit {
                for idx in ((last_idx + 1)..PG_TABLE_ENTRIES).rev() {
                    let q = cache.add(idx);
                    let val = *q;
                    if (val & mask) == e {
                        virt_page += (idx as u32) << PAGE_SIZE_LOG;
                        p = q;
                        hit = true;
                        break;
                    } else if free.is_null() && (val & PG_TABLE_PRESENT) == 0 {
                        free = q;
                    }
                }
            }

            if !hit {
                p = free;
                if p.is_null() {
                    for idx in 0..PG_TABLE_ENTRIES {
                        let q = cache.add(idx);
                        if (*q & PG_TABLE_CACHE) != 0 {
                            p = q;
                            break;
                        }
                    }
                }
                if p.is_null() {
                    panic(c"page_map_any(): page mapping cache is full".as_ptr());
                }

                let idx = ((p as usize) - (cache as usize)) / size_of::<u32>();
                virt_page += (idx as u32) << PAGE_SIZE_LOG;
                *p = 0;
            }
        }

        *p &= !PG_TABLE_CACHE;
        if *p == 0 {
            *p = PG_TABLE_PRESENT | PG_TABLE_ALLOC | PG_TABLE_RW | ((page as u32) & PG_TABLE_ADDR);
            call_flush_tlb(virt_page as *mut c_void);
        }

        LAST_MAPPED_PAGE = p;
        irq_restore(irq_flags);
    }
    virt_page as *mut c_void
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_unmap(pg_dir: *mut *mut u32, page: *mut c_void) {
    if (page as u32) < dynamic_ram_offset() {
        return;
    }

    unsafe {
        let irq_flags = irq_disable();
        let cache_end = PG_MAP_CACHE_ADDR + ((PG_TABLE_ENTRIES * PAGE_SIZE) as u32);
        let page_u = page as u32;

        if page_u >= PG_MAP_CACHE_ADDR && page_u < cache_end {
            let p = PAGE_MAP_CACHE.add(page_table(page));
            if (*p & PG_TABLE_PRESENT) == 0 {
                panic(c"page_unmap(): trying to unmap unused page".as_ptr());
            } else {
                *p |= PG_TABLE_CACHE;
            }
        } else {
            if page_used(pg_dir, page) == 0 {
                panic(c"page_unmap(): trying to unmap unused page".as_ptr());
            }

            let dir_entry = *pg_dir.add(page_dir(page)) as u32;
            let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;

            *p.add(page_table(page)) &= !PG_TABLE_PRESENT;
            call_flush_tlb(page);

            page_unmap(pg_get_cr3(), p as *mut c_void);

            let table_idx = page_dir(page) as c_int;
            if page_table_empty(pg_dir, table_idx) != 0 {
                page_table_free(pg_dir, table_idx);
            }
        }

        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn page_flush(pg_dir: *mut *mut u32) {
    unsafe {
        let irq_flags = irq_disable();
        let dyn_off = dynamic_ram_offset();

        let mut i = 0;
        while i < PG_DIR_ENTRIES {
            let dir_entry = *pg_dir.add(i) as u32;
            if (dir_entry & PG_DIR_PRESENT) == 0 {
                i += 1;
                continue;
            }

            let p = page_map_any(pg_get_cr3(), pg_entry_to_addr(dir_entry) as *mut c_void) as *mut u32;
            let mut j = 0;
            while j < PG_TABLE_ENTRIES {
                let pte = *p.add(j);
                if (pte & PG_TABLE_PRESENT) != 0 {
                    let addr = pg_entry_to_addr(pte);
                    if addr >= dyn_off {
                        rbmap_free(addr as *mut c_void);
                    }
                    *p.add(j) &= !PG_TABLE_PRESENT;
                }
                j += 1;
            }
            page_unmap(pg_get_cr3(), p as *mut c_void);
            page_table_free(pg_dir, i as c_int);
            i += 1;
        }

        irq_restore(irq_flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn paging_init() {
    unsafe {
        let pg_dir = kernel_pg_dir();
        let pg_table0 = kernel_pg_table0();
        let pg_map_cache = kernel_pg_map_cache();

        page_zerofill(pg_dir as *mut c_void);
        page_zerofill(pg_table0 as *mut c_void);

        pg_table_linear_fill(
            pg_table0,
            ptr::null_mut(),
            (PG_TABLE_RW | PG_TABLE_PRESENT) as c_int,
            kernel_id_pages(),
        );

        *pg_dir = ((pg_table0 as u32) | PG_DIR_RW | PG_DIR_PRESENT) as *mut u32;

        memset4(
            pg_map_cache as *mut c_void,
            PG_TABLE_ALLOC,
            PG_TABLE_ENTRIES as c_int,
        );
        *pg_dir.add(PG_MAP_CACHE_DIR) =
            ((pg_map_cache as u32) | PG_DIR_RW | PG_DIR_PRESENT) as *mut u32;
        PAGE_MAP_CACHE = pg_map_cache;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mm_init() {
    unsafe {
        flush_tlb = Some(flush_all_tlb_cb);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn Pagination(mbi: *mut MultibootInfo) {
    unsafe {
        e820_map_init(mbi);
        rbmap_init();
        paging_init();
    }
}
