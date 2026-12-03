use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::ffi::{FileStruct, Filet, Process, ALL_READ, LOCKED, ONE_READ, STATIC_FILE, UNLOCKED};
use crate::klib::mutex::{mutex_destroy, mutex_init, mutex_lock, mutex_remove, mutex_unlock, mutex_wait};
use crate::mm::kalloc::{kalloc, kfree};
use crate::scheduler::current;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn creer_file(mode: c_int, size: c_int) -> *mut FileStruct {
    unsafe {
        let f = kalloc(size_of::<FileStruct>() as c_int) as *mut FileStruct;
        if f.is_null() {
            return ptr::null_mut();
        }
        (*f).mutex = ptr::null_mut();
        (*f).queue = ptr::null_mut();
        mutex_init(&raw mut (*f).mutex, UNLOCKED);
        mutex_init(&raw mut (*f).queue, LOCKED);
        (*f).deb = ptr::null_mut();
        (*f).fin = ptr::null_mut();
        (*f).mode = mode;
        (*f).static_deb = 0;
        (*f).static_fin = 0;
        if size > 0 {
            (*f).mode |= STATIC_FILE;
        }
        (*f).size_max = size;
        if size > 0 {
            (*f).static_tab = kalloc(size * (size_of::<*mut c_void>() as c_int)) as *mut *mut c_void;
            if (*f).static_tab.is_null() {
                mutex_destroy((*f).mutex);
                mutex_destroy((*f).queue);
                kfree(f as *mut c_void);
                return ptr::null_mut();
            }
        } else {
            (*f).static_tab = ptr::null_mut();
        }
        (*f).waiting = 0;
        (*f).size = 0;
        f
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn destroy_file(f: *mut FileStruct) -> c_int {
    if f.is_null() {
        return 0;
    }
    unsafe {
        let flags = irq_disable();
        if ((*f).mode & STATIC_FILE) == 0 {
            while file_vide(f) == 0 {
                defiler_unsafe(f);
            }
        } else {
            kfree((*f).static_tab as *mut c_void);
        }
        mutex_destroy((*f).mutex);
        mutex_destroy((*f).queue);
        kfree(f as *mut c_void);
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_vide(f: *mut FileStruct) -> c_int {
    unsafe {
        if ((*f).mode & STATIC_FILE) == 0 {
            (*f).deb.is_null() as c_int
        } else {
            ((*f).size == 0) as c_int
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn enfiler(elt: *mut c_void, f: *mut FileStruct) -> c_int {
    unsafe {
        let flags = irq_disable();
        let ret = enfiler_unsafe(elt, f);
        irq_restore(flags);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn enfiler_unsafe(elt: *mut c_void, f: *mut FileStruct) -> c_int {
    unsafe {
        if ((*f).mode & STATIC_FILE) == 0 {
            let node = kalloc(size_of::<Filet>() as c_int) as *mut Filet;
            if node.is_null() {
                return -1;
            }
            (*node).tete = elt;
            (*node).corps = ptr::null_mut();
            if (*f).deb.is_null() {
                (*f).fin = node;
            } else {
                (*(*f).deb).corps = node;
            }
            (*f).deb = node;
            (*f).size += 1;
        } else {
            if (*f).size == (*f).size_max {
                return -1;
            }
            *(*f).static_tab.add((*f).static_fin as usize) = elt;
            (*f).static_fin = ((*f).static_fin + 1) % (*f).size_max;
            (*f).size += 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn dernier(f: *mut FileStruct) -> *mut c_void {
    unsafe {
        if ((*f).mode & STATIC_FILE) == 0 {
            (*(*f).fin).tete
        } else {
            *(*f).static_tab.add((*f).static_deb as usize)
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn defiler(f: *mut FileStruct) -> c_int {
    unsafe {
        let flags = irq_disable();
        let ret = defiler_unsafe(f);
        irq_restore(flags);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn defiler_unsafe(f: *mut FileStruct) -> c_int {
    unsafe {
        if ((*f).mode & STATIC_FILE) == 0 {
            if (*f).deb.is_null() {
                return -1;
            }
            if (*f).deb == (*f).fin {
                kfree((*f).deb as *mut c_void);
                (*f).deb = ptr::null_mut();
                (*f).fin = ptr::null_mut();
            } else {
                let node = (*f).fin;
                (*f).fin = (*node).corps;
                kfree(node as *mut c_void);
            }
            if (*f).size > 0 {
                (*f).size -= 1;
            }
        } else {
            if (*f).size == 0 {
                return -1;
            }
            (*f).static_deb = ((*f).static_deb + 1) % (*f).size_max;
            (*f).size -= 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_read(f: *mut FileStruct) -> *mut c_void {
    unsafe {
        let flags = irq_disable();
        (*current).fifo = f;
        while file_vide(f) != 0 {
            (*f).waiting += 1;
            mutex_lock((*f).queue);
            (*f).waiting -= 1;
            if file_vide(f) == 0 {
                let valeur = dernier(f);
                if (*f).waiting == 0 || ((*f).mode & ONE_READ) != 0 {
                    defiler_unsafe(f);
                }
                (*current).fifo = ptr::null_mut();
                irq_restore(flags);
                return valeur;
            }
        }
        let valeur = dernier(f);
        defiler_unsafe(f);
        (*current).fifo = ptr::null_mut();
        irq_restore(flags);
        valeur
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_remove(f: *mut FileStruct, p: *mut Process) -> c_int {
    if f.is_null() {
        return 0;
    }
    unsafe {
        let flags = irq_disable();
        let ret = mutex_remove((*f).queue, p);
        if ret == 1 && (*f).waiting > 0 {
            (*f).waiting -= 1;
        }
        irq_restore(flags);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_read_nobloc(f: *mut FileStruct, res: *mut *mut c_void) -> c_int {
    unsafe {
        let flags = irq_disable();
        if file_vide(f) == 0 {
            let valeur = dernier(f);
            defiler_unsafe(f);
            *res = valeur;
            irq_restore(flags);
            1
        } else {
            irq_restore(flags);
            0
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_write(f: *mut FileStruct, elt: *mut c_void) {
    unsafe {
        let flags = irq_disable();
        if enfiler_unsafe(elt, f) == 0 {
            if ((*f).mode & ONE_READ) != 0 && mutex_wait((*f).queue) != 0 {
                mutex_unlock((*f).queue);
            }
            if ((*f).mode & ALL_READ) != 0 {
                while mutex_wait((*f).queue) != 0 {
                    mutex_unlock((*f).queue);
                }
            }
        }
        irq_restore(flags);
    }
}
