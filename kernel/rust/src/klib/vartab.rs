use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::ffi::VarTab;
use crate::klib::mem::{memcpy, memmove};
use crate::mm::kalloc::{kalloc, kfree};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_new_tab(size: c_int, cellsize: c_int, increment: c_int) -> *mut VarTab {
    if size < 0 || cellsize <= 0 || increment <= 0 {
        return ptr::null_mut();
    }
    unsafe {
        let ret = kalloc(size_of::<VarTab>() as c_int) as *mut VarTab;
        if ret.is_null() {
            return ptr::null_mut();
        }
        (*ret).size = size;
        (*ret).cellsize = cellsize;
        (*ret).increment = increment;
        (*ret).occuped = 0;
        (*ret).data = kalloc(size * cellsize);
        if (*ret).data.is_null() {
            kfree(ret as *mut c_void);
            return ptr::null_mut();
        }
        ret
    }
}

unsafe fn increment_tab_n(tab: *mut VarTab, n: c_int) {
    unsafe {
        if (*tab).occuped + n > (*tab).size {
            let old_taille = (*tab).size;
            while (*tab).occuped + n > (*tab).size {
                if (*tab).increment == 0 {
                    (*tab).size *= 2;
                } else {
                    (*tab).size += (*tab).increment;
                }
            }
            let newdata = kalloc((*tab).size * (*tab).cellsize);
            if !newdata.is_null() {
                memcpy(
                    newdata,
                    (*tab).data,
                    (old_taille * (*tab).cellsize) as usize,
                );
                kfree((*tab).data);
                (*tab).data = newdata;
                (*tab).occuped += n;
            }
        } else {
            (*tab).occuped += n;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_to_tab(tab: *mut VarTab, data: *mut c_void) -> c_int {
    unsafe {
        increment_tab_n(tab, 1);
        let dst = ((*tab).data as *mut u8)
            .add((((*tab).occuped - 1) * (*tab).cellsize) as usize)
            as *mut c_void;
        memcpy(dst, data, (*tab).cellsize as usize);
        (*tab).occuped - 1
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn remove_from_tab(tab: *mut VarTab, position: c_int) -> c_int {
    unsafe {
        if position < 0 || position > (*tab).occuped - 1 {
            return -1;
        }
        let dst = ((*tab).data as *mut u8).add((position * (*tab).cellsize) as usize);
        let src = ((*tab).data as *mut u8).add(((position + 1) * (*tab).cellsize) as usize);
        memmove(dst, src, ((*tab).occuped - position - 1) as usize);
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_to_tab_at(
    tab: *mut VarTab,
    _data: *mut c_void,
    at: c_int,
) -> c_int {
    unsafe {
        if at < 0 || at > (*tab).occuped - 1 {
            return -1;
        }
        increment_tab_n(tab, 1);
        let dst = ((*tab).data as *mut u8).add(((at + 1) * (*tab).cellsize) as usize);
        let src = ((*tab).data as *mut u8).add((at * (*tab).cellsize) as usize);
        memmove(dst, src, ((*tab).occuped - at) as usize);
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn replace_in_tab_at(
    tab: *mut VarTab,
    data: *mut c_void,
    at: c_int,
) -> c_int {
    unsafe {
        if at < 0 || at > (*tab).occuped - 1 {
            return -1;
        }
        let dst = ((*tab).data as *mut u8).add((at * (*tab).cellsize) as usize) as *mut c_void;
        memcpy(dst, data, (*tab).cellsize as usize);
        0
    }
}
