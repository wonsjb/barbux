use core::ffi::c_char;
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{char_drivers_beg, char_drivers_end, CharDriver};
use crate::list::c_strncmp;

static mut FIRST_CHAR: *mut CharDriver = ptr::null_mut();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_all_char_drivers() {
    unsafe {
        FIRST_CHAR = ptr::null_mut();
        let mut char_driver_filler = &raw mut FIRST_CHAR;
        let mut iter = &raw mut char_drivers_beg;
        let end = &raw mut char_drivers_end;

        while (iter as usize) < (end as usize) {
            *char_driver_filler = iter;
            printk(c"Will init char device %s\n".as_ptr(), (*iter).name);
            let res = match (*iter).init {
                Some(f) => f(iter),
                None => -1,
            };
            if res == 0 {
                printk(c"Char device %s init is OK\n".as_ptr(), (*iter).name);
            } else {
                printk(
                    c"Char device %s init failed (return code = %d)\n".as_ptr(),
                    (*iter).name,
                    res,
                );
            }
            char_driver_filler = &raw mut (*iter).next;
            *char_driver_filler = ptr::null_mut();
            iter = iter.add(1);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_first_char() -> *mut CharDriver {
    unsafe { FIRST_CHAR }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_next_char_driver(driver: *mut CharDriver) -> *mut CharDriver {
    if driver.is_null() {
        return ptr::null_mut();
    }
    unsafe { (*driver).next }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_char_driver_by_name(name: *const c_char) -> *mut CharDriver {
    unsafe {
        let mut achar = FIRST_CHAR;
        while !achar.is_null() {
            if c_strncmp(name, (*achar).name, 255) == 0 {
                return achar;
            }
            achar = (*achar).next;
        }
    }
    ptr::null_mut()
}
