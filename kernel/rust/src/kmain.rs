use core::ffi::c_char;
use core::ptr;

use crate::arch::x86_32::{bmodules_startup, hlt};
use crate::core_drivers::init_all_core_drivers;
use crate::cpu::cpus_print;
use crate::exec::fork_exec;
use crate::drivers::block::{get_block_driver_by_name, init_all_block_drivers};
use crate::drivers::char_dev::init_all_char_drivers;
use crate::drivers::clavier::init_clavier;
use crate::drivers::console::{init_console, printk};
use crate::drivers::net::net_utils::init_all_network_drivers;
use crate::drivers::video::{clear, init_video};
use crate::ffi::{BARBUX_MAJOR_VERSION, BARBUX_MINOR_VERSION, BARBUX_PATCH_VERSION};
use crate::fs::fs_utils::{get_fs_by_name, init_all_fs_drivers};
use crate::fs::vfs::{vfs_init, vfs_mount};
use crate::mm::kalloc::kalloc_init;
use crate::mm::mem::{minfo, print_mem_infos};
use crate::module::bmodules_init;
use crate::panic::panic;
use crate::process::{kernel_thread, process_exit};
use crate::scheduler::{current, init_scheduling, kschedule};

#[unsafe(no_mangle)]
pub static mut command_line: [c_char; 256] = [0; 256];

unsafe fn print_banner() {
    unsafe {
        printk(
            c"\x1b\x06Barbux\x1b\x07 version \x1b\x05%d.%d.%d\x1b\x07 (Rust)\n".as_ptr(),
            BARBUX_MAJOR_VERSION,
            BARBUX_MINOR_VERSION,
            BARBUX_PATCH_VERSION,
        );
        printk(c"Copyright (c) 2003-2006 The Barbux Team\n\n".as_ptr());
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kernel_idle() -> ! {
    unsafe {
        loop {
            hlt();
            kschedule();
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_start() {
    unsafe {
        (*current).priority = 100;
        init_clavier();

        printk(c"Mounting / ...\n".as_ptr());
        vfs_init();

        init_all_core_drivers();
        init_all_fs_drivers();
        init_all_block_drivers();
        init_all_network_drivers();
        init_all_char_drivers();

        let boot_fs = c"vfat".as_ptr();
        let boot_driver = c"floppy".as_ptr();
        let boot_device = c"floppy".as_ptr();
        let boot_location = c"/floppy".as_ptr();
        let init_filename = c"/floppy/init".as_ptr();

        printk(c"Looking for boot fs : %s\n".as_ptr(), boot_fs);
        let fs_boot = get_fs_by_name(boot_fs);
        if fs_boot.is_null() {
            panic(c"boot fs not found...".as_ptr());
        }

        printk(c"Looking for boot driver : %s\n".as_ptr(), boot_driver);
        let driver_boot = get_block_driver_by_name(boot_driver);
        if driver_boot.is_null() {
            panic(c"boot driver not found".as_ptr());
        }

        printk(c"Looking for boot device : %s\n".as_ptr(), boot_device);
        let get_dev = (*driver_boot).get_device;
        let block_boot = match get_dev {
            Some(f) => f(boot_device, driver_boot),
            None => ptr::null_mut(),
        };
        if block_boot.is_null() {
            panic(c"boot device not found".as_ptr());
        }

        printk(c"Mounting boot fs...\n".as_ptr());
        let res = vfs_mount(boot_location, fs_boot, block_boot);
        if res != 0 {
            panic(c"cannot mount boot fs on boot device".as_ptr());
        }

        printk(c"Looking for init binary : %s\n".as_ptr(), init_filename);
        printk(
            c"Kernel Heap usage: %d pages\n".as_ptr(),
            (&raw const minfo).read().heap_pages,
        );

        let pid = fork_exec(init_filename, 0, 0);
        if pid == -1 {
            panic(c"fork_exec failed".as_ptr());
        }

        printk(c"Created init process number %d\n".as_ptr(), pid);
        process_exit(current);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn main() -> ! {
    unsafe {
        current = ptr::null_mut();

        bmodules_init();
        kalloc_init();

        init_video();
        clear();
        init_console();
        print_banner();
        printk(
            c"Kernel command line: %s\n".as_ptr(),
            (&raw const command_line) as *const c_char,
        );

        bmodules_startup();
        cpus_print();
        print_mem_infos();

        init_scheduling();

        kernel_thread(init_start);
        kernel_idle();
    }
}
