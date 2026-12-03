use core::ffi::{c_char, c_int, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{init_hardware_context, irq_disable, irq_restore};
use crate::ffi::{
    user_const_data_addr, user_data_addr, user_env_addr, user_stack_addr, user_text_addr, Fichier,
    MemProc, LOCKED, O_RDONLY, PAGE_SIZE, RUNNING, UNLOCKED,
};
use crate::fs::fichier::create_fichier;
use crate::fs::vfs::vfs_open;
use crate::klib::mem::memset;
use crate::klib::mutex::mutex_init;
use crate::mm::memprocess::{create_mem_process, kernel_clean};
use crate::process::{create_process, go_to_sleep, proc0, process_exit};
use crate::scheduler::current;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn fork_exec(
    name: *const c_char,
    console: c_int,
    block: c_int,
) -> c_int {
    unsafe {
        let mut binary_file: Fichier = zeroed();
        binary_file.owner = proc0;

        if vfs_open(&raw mut binary_file, name, O_RDONLY) != 0 {
            return -1;
        }

        let a_size = binary_file.size;
        if a_size <= 0 {
            if let Some(close_fn) = binary_file.close {
                close_fn(&raw mut binary_file);
            }
            return -1;
        }

        let p = create_process(0);
        if p.is_null() {
            if let Some(close_fn) = binary_file.close {
                close_fn(&raw mut binary_file);
            }
            return -1;
        }
        let pid = (*p).pid;

        let mut nb_code_pages = (a_size + (PAGE_SIZE as c_int) - 1) / (PAGE_SIZE as c_int) + 4;
        if nb_code_pages < 10 {
            nb_code_pages = 10;
        }

        let u_text = (&raw const user_text_addr) as *mut c_void;
        let u_data = (&raw const user_data_addr) as *mut c_void;
        let u_const = (&raw const user_const_data_addr) as *mut c_void;
        let u_stack = (&raw const user_stack_addr) as *mut c_void;
        let u_env = (&raw const user_env_addr) as *mut c_void;

        let mut m: MemProc = zeroed();
        m.in_cfg.num_process = pid;
        m.in_cfg.nb_code_page = nb_code_pages;
        m.in_cfg.code_entry = u_text;
        m.in_cfg.nb_data_pages = 0;
        m.in_cfg.data_entry = u_data;
        m.in_cfg.nb_stack_pages = 10;
        m.in_cfg.stack_entry = u_stack;

        (*p).implant.code = u_text;
        (*p).implant.data = u_data;
        (*p).implant.constdata = u_const;
        (*p).implant.pile = u_stack;
        (*p).implant.env = u_env;

        create_mem_process(&raw mut m, p);
        init_hardware_context(p, u_text as usize as u32, (u_stack as usize as u32).wrapping_add(0x9fec));

        (*p).semaphore = 0;
        (*p).parent = current;
        (*p).signal_parent = if block != 0 { 1 } else { 0 };
        (*p).priority = 5;
        (*p).console = console;
        (*p).wait_fils = 0;
        (*p).wait_for_wait = 0;
        (*p).nb_fils = 0;
        (*p).fils_waiting = ptr::null_mut();

        let read_res = match binary_file.read {
            Some(read_fn) => read_fn(m.out.code_entry as *mut c_char, a_size, &raw mut binary_file),
            None => -1,
        };
        if read_res != a_size {
            if let Some(close_fn) = binary_file.close {
                close_fn(&raw mut binary_file);
            }
            kernel_clean(&raw mut m);
            process_exit(p);
            return -1;
        }

        let total_code_bytes = (nb_code_pages as usize) * PAGE_SIZE;
        if total_code_bytes > (a_size as usize) {
            memset(
                (m.out.code_entry as *mut u8).add(a_size as usize) as *mut c_void,
                0,
                total_code_bytes - (a_size as usize),
            );
        }

        if let Some(close_fn) = binary_file.close {
            close_fn(&raw mut binary_file);
        }

        create_fichier(p);
        kernel_clean(&raw mut m);

        mutex_init(&raw mut (*p).mutex_wait, UNLOCKED);
        mutex_init(&raw mut (*p).mutex_wait2, LOCKED);
        mutex_init(&raw mut (*p).mutex_wait3, LOCKED);

        let flags = irq_disable();
        (*current).nb_fils += 1;
        (*p).state = RUNNING;
        if block != 0 {
            go_to_sleep(0);
        }
        irq_restore(flags);

        let _ = size_of::<MemProc>();
        pid
    }
}
