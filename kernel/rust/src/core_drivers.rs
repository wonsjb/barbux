use core::ffi::c_char;
use core::ptr;

use crate::drivers::console::printk;
use crate::ffi::{
    core_drivers_beg, core_drivers_end, CoreDriver, CORE_FAILED, CORE_NOT_INIT, CORE_SUCCES,
};
use crate::list::{c_strcmp, c_strncmp};

static mut FIRST_CORE: *mut CoreDriver = ptr::null_mut();

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_all_core_drivers() {
    unsafe {
        let beg = &raw mut core_drivers_beg as *mut CoreDriver;
        let end = &raw mut core_drivers_end as *mut CoreDriver;

        let mut iter = beg;
        while (iter as usize) < (end as usize) {
            (*iter).state = CORE_NOT_INIT;
            (*iter).usage_nb = 0;
            iter = iter.add(1);
        }

        loop {
            let mut done = false;
            iter = beg;
            while (iter as usize) < (end as usize) {
                if (*iter).state != CORE_NOT_INIT {
                    iter = iter.add(1);
                    continue;
                }

                let mut deps = (*iter).deps;
                while !deps.is_null() && !(*deps).is_null() {
                    let dep_name = *deps;
                    let mut iter2 = beg;
                    while (iter2 as usize) < (end as usize) {
                        if c_strcmp((*iter2).name, dep_name) == 0 {
                            break;
                        }
                        iter2 = iter2.add(1);
                    }
                    if (iter2 as usize) >= (end as usize) {
                        printk(
                            c"Error : core driver %s depends on %s which does not exist\n".as_ptr(),
                            (*iter).name,
                            dep_name,
                        );
                        (*iter).state = CORE_FAILED;
                        break;
                    }
                    if (*iter2).state == CORE_FAILED {
                        printk(
                            c"Error : core driver %s depends on %s which has failed\n".as_ptr(),
                            (*iter).name,
                            dep_name,
                        );
                        (*iter).state = CORE_FAILED;
                        break;
                    }
                    if (*iter2).state == CORE_NOT_INIT {
                        break;
                    }
                    deps = deps.add(1);
                }

                if deps.is_null() || (*deps).is_null() {
                    printk(c"Trying to init driver %s\n".as_ptr(), (*iter).name);
                    let res = match (*iter).init {
                        Some(f) => f(iter),
                        None => -1,
                    };
                    if res == 0 {
                        (*iter).state = CORE_SUCCES;
                        done = true;
                        printk(c"Driver %s successfully loaded\n".as_ptr(), (*iter).name);
                    } else {
                        printk(
                            c"Driver %s init failed (returned %d)\n".as_ptr(),
                            (*iter).name,
                            res,
                        );
                        (*iter).state = CORE_FAILED;
                    }
                }

                iter = iter.add(1);
            }

            if !done {
                break;
            }
        }

        let mut filler = &raw mut FIRST_CORE;
        FIRST_CORE = ptr::null_mut();
        iter = beg;
        while (iter as usize) < (end as usize) {
            *filler = iter;
            filler = &raw mut (*iter).next;
            *filler = ptr::null_mut();
            iter = iter.add(1);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn core_first_core_driver() -> *mut CoreDriver {
    unsafe { FIRST_CORE }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_first_core_driver() -> *mut CoreDriver {
    unsafe { FIRST_CORE }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_next_core_driver(driver: *mut CoreDriver) -> *mut CoreDriver {
    unsafe {
        if driver.is_null() {
            return ptr::null_mut();
        }
        (*driver).next
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_core_driver_by_name(name: *const c_char) -> *mut CoreDriver {
    unsafe {
        let mut acore = FIRST_CORE;
        while !acore.is_null() {
            if c_strncmp(name, (*acore).name, 255) == 0 {
                return acore;
            }
            acore = (*acore).next;
        }
        ptr::null_mut()
    }
}
