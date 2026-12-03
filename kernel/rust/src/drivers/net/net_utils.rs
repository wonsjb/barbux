use core::ffi::c_char;
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{net_drivers_beg, net_drivers_end, NetworkDriver};
use crate::list::c_strncmp;

static mut FIRST_NETWORK: *mut NetworkDriver = ptr::null_mut();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_all_network_drivers() {
    unsafe {
        FIRST_NETWORK = ptr::null_mut();
        let mut filler = &raw mut FIRST_NETWORK;
        let mut iter = &raw mut net_drivers_beg;
        let end = &raw mut net_drivers_end;

        while (iter as usize) < (end as usize) {
            *filler = iter;
            printk(c"Will init network driver %s\n".as_ptr(), (*iter).name);
            let res = match (*iter).init {
                Some(f) => f(iter),
                None => -1,
            };
            if res == 0 {
                printk(
                    c"Network driver %s init is OK\n".as_ptr(),
                    (*iter).name,
                );
            } else {
                printk(
                    c"Network driver %s init failed (return code = %d)\n".as_ptr(),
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
pub unsafe extern "C" fn get_first_network() -> *mut NetworkDriver {
    unsafe { FIRST_NETWORK }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_next_network_driver(driver: *mut NetworkDriver) -> *mut NetworkDriver {
    if driver.is_null() {
        return ptr::null_mut();
    }
    unsafe { (*driver).next }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_network_driver_by_name(name: *const c_char) -> *mut NetworkDriver {
    unsafe {
        let mut cur = FIRST_NETWORK;
        while !cur.is_null() {
            if c_strncmp(name, (*cur).name, 255) == 0 {
                return cur;
            }
            cur = (*cur).next;
        }
    }
    ptr::null_mut()
}
