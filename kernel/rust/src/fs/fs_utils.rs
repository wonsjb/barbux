use core::ffi::{c_char, c_int};
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{fs_drivers_beg, fs_drivers_end, FsDriver};
use crate::list::c_strncmp;

static mut FIRST_FS: *mut FsDriver = ptr::null_mut();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_all_fs_drivers() {
    unsafe {
        FIRST_FS = ptr::null_mut();
        let mut filler = &raw mut FIRST_FS;
        let mut iter = &raw mut fs_drivers_beg;
        let end = &raw mut fs_drivers_end;

        while (iter as usize) < (end as usize) {
            *filler = iter;
            printk(c"Will init fs %s\n".as_ptr(), (*iter).name);
            let res: c_int = match (*iter).init {
                Some(f) => f(iter),
                None => -1,
            };
            if res == 0 {
                printk(c"Fs %s init is OK\n".as_ptr(), (*iter).name);
            } else {
                printk(
                    c"Fs %s init failed (return code = %d)\n".as_ptr(),
                    (*iter).name,
                    res,
                );
            }
            filler = &raw mut (*iter).next;
            *filler = ptr::null_mut();
            iter = iter.add(1);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_first_fs() -> *mut FsDriver {
    unsafe { FIRST_FS }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_next_fs(driver: *mut FsDriver) -> *mut FsDriver {
    if driver.is_null() {
        return ptr::null_mut();
    }
    unsafe { (*driver).next }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_fs_by_name(name: *const c_char) -> *mut FsDriver {
    if name.is_null() {
        return ptr::null_mut();
    }
    unsafe {
        let mut afs = FIRST_FS;
        while !afs.is_null() {
            if c_strncmp(name, (*afs).name, 255) == 0 {
                return afs;
            }
            afs = (*afs).next;
        }
    }
    ptr::null_mut()
}
