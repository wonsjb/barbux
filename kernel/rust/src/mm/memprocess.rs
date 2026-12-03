use core::ffi::{c_int, c_uint, c_void};

use crate::ffi::{
    barbux_pg_dir_addr, c_ulong, dynam_ram_offset_addr, MemProc, Process, KSTACK_SZ, PAGE_SIZE,
};
use crate::mm::memzone::{
    mm_add_section, mm_create_space, mm_get_cr3, mm_get_phys_cr3, mm_get_phys_meminfo,
};
use crate::mm::pagination::{page_addr, page_flush, page_map, page_unmap};
use crate::panic::panic;

#[inline]
fn kernel_pg_dir() -> *mut *mut u32 {
    (&raw const barbux_pg_dir_addr) as *mut *mut u32
}

#[inline]
fn kernel_id_pages() -> c_int {
    (((&raw const dynam_ram_offset_addr) as usize as u32) / (PAGE_SIZE as u32)) as c_int
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn create_mem_process(mem_proc: *mut MemProc, proc_p: *mut Process) -> c_int {
    unsafe {
        let a_space = mm_create_space(3);
        (*proc_p).space = a_space;
        (*mem_proc).out.cr3 = mm_get_phys_cr3(a_space);
        (*proc_p).meminfo = mm_get_phys_meminfo((*proc_p).space) as *mut c_void;

        let mut e: u32 = 0xc000_0000;
        let cr3 = mm_get_cr3(a_space) as *mut c_ulong;
        let mut i: usize = 0;
        while i < 1024 {
            *cr3.add(i) = 0;
            i += 1;
        }

        (*mem_proc).out.code_entry = e as *mut c_void;
        if mm_add_section(
            a_space,
            (*mem_proc).in_cfg.code_entry,
            (*mem_proc).in_cfg.nb_code_page,
            e as *mut c_void,
        ) != 0
        {
            panic(c"CreateMemProcess(): unable to allocate code pages".as_ptr());
        }
        e = e.wrapping_add(0x1000u32.wrapping_mul((*mem_proc).in_cfg.nb_code_page as u32));

        (*mem_proc).out.data_entry = e as *mut c_void;
        if mm_add_section(
            a_space,
            (*mem_proc).in_cfg.data_entry,
            (*mem_proc).in_cfg.nb_data_pages,
            e as *mut c_void,
        ) != 0
        {
            panic(c"CreateMemProcess(): unable to allocate data pages".as_ptr());
        }
        e = e.wrapping_add(0x1000u32.wrapping_mul((*mem_proc).in_cfg.nb_data_pages as u32));

        if mm_add_section(
            a_space,
            (*mem_proc).in_cfg.stack_entry,
            (*mem_proc).in_cfg.nb_stack_pages,
            e as *mut c_void,
        ) != 0
        {
            panic(c"CreateMemProcess(): unable to allocate stack pages".as_ptr());
        }
        e = e.wrapping_add(0x1000u32.wrapping_mul((*mem_proc).in_cfg.nb_stack_pages as u32));

        (*mem_proc).out.stack_entry = e.wrapping_sub(1) as *mut c_void;

        let id_pages = kernel_id_pages();
        let mut j: c_int = 0;
        while j < id_pages {
            let p = ((j as u32) * (PAGE_SIZE as u32)) as *mut c_void;
            page_map(cr3 as *mut *mut u32, p, p);
            j += 1;
        }

        e = ((*proc_p).stack.wrapping_sub(KSTACK_SZ)) & 0xffff_f000;
        while e < (*proc_p).stack {
            let phys = page_addr(kernel_pg_dir(), e as *mut c_void);
            if page_map(cr3 as *mut *mut u32, phys, e as *mut c_void) != 0 {
                panic(c"create_mem_process(): unable to map new process' kernel stack".as_ptr());
            }
            e = e.wrapping_add(PAGE_SIZE as u32);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kernel_clean(mem_proc: *mut MemProc) -> c_int {
    unsafe {
        let mut i: c_int = 0;
        while i < (*mem_proc).in_cfg.nb_code_page {
            let va = ((*mem_proc).out.code_entry as usize).wrapping_add((i as usize) * PAGE_SIZE)
                as *mut c_void;
            page_unmap(kernel_pg_dir(), va);
            i += 1;
        }

        i = 0;
        while i < (*mem_proc).in_cfg.nb_data_pages {
            let va = ((*mem_proc).out.data_entry as usize).wrapping_add((i as usize) * PAGE_SIZE)
                as *mut c_void;
            page_unmap(kernel_pg_dir(), va);
            i += 1;
        }

        i = 0;
        while i < (*mem_proc).in_cfg.nb_stack_pages {
            let va = ((*mem_proc).out.stack_entry as usize).wrapping_sub((i as usize) * PAGE_SIZE)
                as *mut c_void;
            page_unmap(kernel_pg_dir(), va);
            i += 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn free_mem_process(cr3: c_ulong, _meminfo: c_uint) -> c_int {
    unsafe {
        page_flush(cr3 as *mut *mut u32);
    }
    0
}
