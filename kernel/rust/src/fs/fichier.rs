use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::drivers::console::{
    get_console, user_console_close, user_console_ioctl, user_console_read, user_console_write,
};
use crate::ffi::{Fichier, Process, NB_FICHIER};
use crate::klib::mem::memset;
use crate::mm::kalloc::{kalloc, kfree};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn create_fichier(proc_p: *mut Process) -> c_int {
    unsafe {
        let dest = kalloc((NB_FICHIER * size_of::<*mut Fichier>()) as c_int) as *mut *mut Fichier;
        (*proc_p).fichier = dest;
        if dest.is_null() {
            return -1;
        }
        for i in 0..NB_FICHIER {
            *dest.add(i) = ptr::null_mut();
        }

        let fich0 = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
        if fich0.is_null() {
            kfree(dest as *mut c_void);
            (*proc_p).fichier = ptr::null_mut();
            return -1;
        }
        memset(fich0 as *mut c_void, 0, size_of::<Fichier>());
        (*fich0).write = None;
        (*fich0).close = Some(user_console_close);
        (*fich0).block = 1;
        (*fich0).timeout = 0;
        (*fich0).read = Some(user_console_read);
        (*fich0).ioctl = Some(user_console_ioctl);
        (*fich0).nb = 0;
        (*fich0).data = get_console((*proc_p).console) as *mut c_void;
        (*fich0).owner = proc_p;
        *dest.add(0) = fich0;

        for fd in 1..=2 {
            let fich = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
            if fich.is_null() {
                detruire_fichier(proc_p);
                return -1;
            }
            memset(fich as *mut c_void, 0, size_of::<Fichier>());
            (*fich).close = Some(user_console_close);
            (*fich).read = None;
            (*fich).write = Some(user_console_write);
            (*fich).ioctl = Some(user_console_ioctl);
            (*fich).nb = fd as c_int;
            (*fich).data = get_console((*proc_p).console) as *mut c_void;
            (*fich).owner = proc_p;
            *dest.add(fd) = fich;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn detruire_fichier(proc_p: *mut Process) -> c_int {
    unsafe {
        let dest = (*proc_p).fichier;
        if dest.is_null() {
            return 0;
        }
        for i in 0..NB_FICHIER {
            let f = *dest.add(i);
            if !f.is_null() {
                if let Some(close_fn) = (*f).close {
                    close_fn(f);
                }
                if !(*dest.add(i)).is_null() {
                    kfree((*dest.add(i)) as *mut c_void);
                    *dest.add(i) = ptr::null_mut();
                }
            }
        }
        kfree(dest as *mut c_void);
        (*proc_p).fichier = ptr::null_mut();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_first_libre(dest: *mut *mut Fichier) -> c_int {
    unsafe {
        for i in 0..NB_FICHIER {
            if (*dest.add(i)).is_null() {
                return i as c_int;
            }
        }
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_file_descriptor(p: *mut Process) -> *mut Fichier {
    unsafe {
        let i = get_first_libre((*p).fichier);
        if i < 0 {
            return ptr::null_mut();
        }
        let f = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
        *(*p).fichier.add(i as usize) = f;
        if f.is_null() {
            return ptr::null_mut();
        }
        memset(f as *mut c_void, 0, size_of::<Fichier>());
        (*f).nb = i;
        (*f).owner = p;
        f
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn free_file_descriptor(p: *mut Fichier) -> c_int {
    unsafe {
        let owner = (*p).owner;
        let idx = (*p).nb as usize;
        kfree(p as *mut c_void);
        *(*owner).fichier.add(idx) = ptr::null_mut();
    }
    0
}
