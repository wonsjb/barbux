use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::ffi::{
    FileMutex, FiletMutex, MutexStruct, Process, FREE_BY_LOCK, FREE_BY_UNLOCK, LOCKED, UNLOCKED,
};
use crate::mm::kalloc::{kalloc_mutex, kfree_mutex};
use crate::process::{go_to_sleep, go_to_sleep_value, wake_up, wake_up_value};
use crate::scheduler::current;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn creer_file_mutex() -> *mut FileMutex {
    unsafe {
        let f = kalloc_mutex(size_of::<FileMutex>() as c_int) as *mut FileMutex;
        if f.is_null() {
            return ptr::null_mut();
        }
        (*f).deb = ptr::null_mut();
        (*f).fin = ptr::null_mut();
        f
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn destroy_file_mutex(f: *mut FileMutex) -> c_int {
    if f.is_null() {
        return 0;
    }
    unsafe {
        while file_vide_mutex(f) == 0 {
            let proc_p = dernier_mutex(f);
            defiler_mutex(f, ptr::null_mut());
            wake_up_value(proc_p, ptr::null_mut());
        }
        kfree_mutex(f as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn file_vide_mutex(f: *mut FileMutex) -> c_int {
    unsafe { (*f).deb.is_null() as c_int }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn enfiler_mutex(elt: *mut Process, f: *mut FileMutex) -> c_int {
    unsafe {
        let node = kalloc_mutex(size_of::<FiletMutex>() as c_int) as *mut FiletMutex;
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
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn remove_mutex(elt: *mut Process, f: *mut FileMutex) -> c_int {
    if f.is_null() {
        return 0;
    }
    unsafe {
        let mut node = (*f).fin;
        let mut prev: *mut FiletMutex = ptr::null_mut();
        while !node.is_null() {
            if (*node).tete == elt {
                if prev.is_null() {
                    (*f).fin = (*node).corps;
                } else {
                    (*prev).corps = (*node).corps;
                }
                if node == (*f).deb {
                    (*f).deb = prev;
                }
                kfree_mutex(node as *mut c_void);
                return 1;
            }
            prev = node;
            node = (*node).corps;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn dernier_mutex(f: *mut FileMutex) -> *mut Process {
    unsafe { (*(*f).fin).tete }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn defiler_mutex(f: *mut FileMutex, mutex: *mut MutexStruct) -> c_int {
    unsafe {
        if (*f).deb.is_null() {
            return -1;
        }
        if (*f).deb == (*f).fin {
            let node = (*f).deb;
            if mutex.is_null() || (*mutex).mode == FREE_BY_UNLOCK {
                kfree_mutex(node as *mut c_void);
            } else if (*mutex).mode == FREE_BY_LOCK {
                (*mutex).free = node as *mut c_void;
            }
            (*f).deb = ptr::null_mut();
            (*f).fin = ptr::null_mut();
        } else {
            let node = (*f).fin;
            (*f).fin = (*node).corps;
            if mutex.is_null() || (*mutex).mode == FREE_BY_UNLOCK {
                kfree_mutex(node as *mut c_void);
            } else if (*mutex).mode == FREE_BY_LOCK {
                (*mutex).free = node as *mut c_void;
            }
        }
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_init(mutex: *mut *mut MutexStruct, m_state: c_int) -> c_int {
    if mutex.is_null() {
        return -1;
    }
    unsafe {
        let flags = irq_disable();
        let m = kalloc_mutex(size_of::<MutexStruct>() as c_int) as *mut MutexStruct;
        *mutex = m;
        if m.is_null() {
            irq_restore(flags);
            return -1;
        }
        let wait = creer_file_mutex();
        if wait.is_null() {
            kfree_mutex(m as *mut c_void);
            *mutex = ptr::null_mut();
            irq_restore(flags);
            return -1;
        }
        (*m).sem = 0;
        (*m).state = m_state;
        (*m).wait = wait;
        (*m).mode = FREE_BY_LOCK;
        (*m).free = ptr::null_mut();
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_mode(mutex: *mut MutexStruct, mode: c_int) -> c_int {
    if mutex.is_null() {
        return -1;
    }
    unsafe {
        if mode == 0 {
            return (*mutex).mode;
        }
        (*mutex).mode = mode;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_destroy(mutex: *mut MutexStruct) -> c_int {
    if mutex.is_null() {
        return 0;
    }
    unsafe {
        let flags = irq_disable();
        destroy_file_mutex((*mutex).wait);
        kfree_mutex(mutex as *mut c_void);
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_lock(mutex: *mut MutexStruct) -> c_int {
    unsafe {
        if current.is_null() || mutex.is_null() {
            return 0;
        }
        let flags = irq_disable();
        if (*mutex).state == UNLOCKED {
            (*mutex).state = LOCKED;
        } else {
            enfiler_mutex(current, (*mutex).wait);
            if (*mutex).mode == FREE_BY_UNLOCK {
                go_to_sleep(0);
            } else if (*mutex).mode == FREE_BY_LOCK {
                let mut mem: *mut c_void = ptr::null_mut();
                (*current).value = ptr::null_mut();
                go_to_sleep_value(0, &mut mem);
                if !mem.is_null() {
                    kfree_mutex(mem);
                }
            }
        }
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_remove(mutex: *mut MutexStruct, p: *mut Process) -> c_int {
    if mutex.is_null() {
        return 0;
    }
    unsafe {
        let flags = irq_disable();
        let res = remove_mutex(p, (*mutex).wait);
        irq_restore(flags);
        res
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_try_lock(mutex: *mut MutexStruct) -> c_int {
    unsafe {
        if current.is_null() || mutex.is_null() {
            return 0;
        }
        let flags = irq_disable();
        if (*mutex).state == UNLOCKED {
            (*mutex).state = LOCKED;
            irq_restore(flags);
            1
        } else {
            irq_restore(flags);
            0
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_unlock(mutex: *mut MutexStruct) -> c_int {
    unsafe {
        if current.is_null() || mutex.is_null() {
            return 0;
        }
        let flags = irq_disable();
        if (*mutex).state != UNLOCKED {
            if file_vide_mutex((*mutex).wait) != 0 {
                (*mutex).state = UNLOCKED;
            } else {
                let proc_p = dernier_mutex((*mutex).wait);
                defiler_mutex((*mutex).wait, mutex);
                if (*mutex).mode == FREE_BY_UNLOCK {
                    wake_up(proc_p);
                } else if (*mutex).mode == FREE_BY_LOCK {
                    wake_up_value(proc_p, (*mutex).free);
                }
            }
        }
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mutex_wait(mutex: *mut MutexStruct) -> c_int {
    if mutex.is_null() {
        return 0;
    }
    unsafe {
        let flags = irq_disable();
        let waiting = (file_vide_mutex((*mutex).wait) == 0) as c_int;
        irq_restore(flags);
        waiting
    }
}
