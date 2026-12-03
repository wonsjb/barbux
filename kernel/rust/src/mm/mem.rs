use core::ffi::{c_char, c_void};
use core::mem::size_of;

use crate::drivers::console::printk;
use crate::ffi::{
    ebss, sbss, E820Entry, E820Map, MemInfo, MemoryMap, MultibootInfo, E820_ACPI, E820_NVS,
    E820_RAM, E820_RESERVED, MAX_E820_ENTRIES, PAGE_SIZE,
};
use crate::klib::mem::memset;
use crate::panic::panic;

const fn zero_e820_entry() -> E820Entry {
    E820Entry {
        start: 0,
        size: 0,
        typ: 0,
    }
}

#[unsafe(no_mangle)]
pub static mut minfo: MemInfo = MemInfo {
    lowmem: 0,
    highmem: 0,
    map: E820Map {
        n_entries: 0,
        entries: [zero_e820_entry(); MAX_E820_ENTRIES],
    },
    phys_pages: 0,
    heap_pages: 0,
    used_pages: 0,
    src: 0,
};

#[inline]
fn check_flag(flags: u32, bit: u32) -> bool {
    (flags & (1 << bit)) != 0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn e820_map_init(mbi: *mut MultibootInfo) {
    unsafe {
        if mbi.is_null() || !check_flag((*mbi).flags, 6) {
            panic(c"MMAP information not provided by multiboot loader".as_ptr());
        }

        minfo.map.n_entries = 0;

        let mut i: usize = 0;
        let mut mmap = (*mbi).mmap_addr as *const MemoryMap;
        let mmap_end = (*mbi).mmap_addr.wrapping_add((*mbi).mmap_length);

        while (mmap as u32) < mmap_end && i < MAX_E820_ENTRIES {
            minfo.map.entries[i].start =
                (((*mmap).base_addr_high as u64) << 32) | ((*mmap).base_addr_low as u64);
            minfo.map.entries[i].size =
                (((*mmap).length_high as u64) << 32) | ((*mmap).length_low as u64);
            minfo.map.entries[i].typ = (*mmap).typ;
            i += 1;

            let step = ((*mmap).size as usize).wrapping_add(size_of::<u32>());
            mmap = (mmap as usize).wrapping_add(step) as *const MemoryMap;
        }
        minfo.map.n_entries = i as i32;

        if !check_flag((*mbi).flags, 0) {
            panic(c"memory size info not provided by multiboot loader".as_ptr());
        }

        minfo.lowmem = (*mbi).mem_lower;
        minfo.highmem = (*mbi).mem_upper;
        minfo.src = 0xe801;

        minfo.phys_pages =
            ((minfo.lowmem.wrapping_add(minfo.highmem)).wrapping_mul(1024)) / (PAGE_SIZE as u32);
        minfo.used_pages = 0;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn e820_str(typ: u32) -> *const c_char {
    match typ {
        E820_RAM => c"Usable".as_ptr(),
        E820_RESERVED => c"Reserved".as_ptr(),
        E820_ACPI => c"ACPI Data".as_ptr(),
        E820_NVS => c"ACPI NVS".as_ptr(),
        _ => c"Unknown".as_ptr(),
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn print_mem_infos() {
    unsafe {
        if minfo.map.n_entries > 0 {
            printk(c"e820 map (%d entries):\n".as_ptr(), minfo.map.n_entries);
            let mut i = 0;
            while i < minfo.map.n_entries {
                let entry = &minfo.map.entries[i as usize];
                printk(
                    c"0x%.8X - 0x%.8x, type: %s\n".as_ptr(),
                    entry.start as u32,
                    (entry.start.wrapping_add(entry.size)) as u32,
                    e820_str(entry.typ),
                );
                i += 1;
            }
        } else {
            printk(c"No e820 map, complain to your BIOS constructor\n".as_ptr());
        }

        printk(
            c"Memory infos (from multiboot): low %d kB, high %d kB, total %d kB\n".as_ptr(),
            minfo.lowmem as i32,
            minfo.highmem as i32,
            minfo.lowmem.wrapping_add(minfo.highmem) as i32,
        );

        printk(
            c"Physical pages: %d used, %d free, %d total\n".as_ptr(),
            minfo.used_pages,
            minfo.phys_pages.wrapping_sub(minfo.used_pages),
            minfo.phys_pages,
        );
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_bss() {
    unsafe {
        let start = &raw const sbss as usize;
        let end = &raw const ebss as usize;
        if end > start {
            memset(start as *mut c_void, 0, end - start);
        }
    }
}
