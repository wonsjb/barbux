use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, get_user_cr3, irq_disable, irq_restore};
use crate::drivers::clavier::load_keymap;
use crate::drivers::console::{add_console, del_console, get_owner, printk, set_console_xy, set_owner};
use crate::drivers::net::ip::do_add_ip;
use crate::drivers::net::socket::socket_create;
use crate::error::get_erreur;
use crate::exec::fork_exec;
use crate::ffi::{
    c_ulong, dynam_ram_offset_addr, Fichier, ProcInfo, Semaphore, BLOCK_FLAG, HZ, MORT,
    NB_FICHIER, PAGE_SIZE, PG_TABLE_US, SLEEPING,
};
use crate::fs::fichier::get_first_libre;
use crate::fs::fs_utils::get_fs_by_name;
use crate::fs::vfs::{vfs_mount, vfs_open};
use crate::klib::mem::{memcpy, memset};
use crate::klib::mutex::{mutex_lock, mutex_unlock};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::mem::minfo;
use crate::mm::memzone::mm_get_cr3;
use crate::mm::pagination::{page_add_flags, page_alloc, page_free, page_used};
use crate::process::{get_process, go_to_sleep, process_exit, wake_up};
use crate::scheduler::{current, jiffies};

pub(crate) unsafe fn is_valid_user_range(ptr: *const c_void, len: usize) -> bool {
    if ptr.is_null() {
        return false;
    }
    let start = ptr as usize as u32;
    let dyn_offset = (&raw const dynam_ram_offset_addr) as usize as u32;
    if start < dyn_offset || start >= 0xC000_0000 {
        return false;
    }
    if len > 0 {
        if len > (u32::MAX as usize) {
            return false;
        }
        match start.checked_add(len as u32) {
            Some(end) if end <= 0xC000_0000 => {}
            _ => return false,
        }
    }
    true
}

unsafe fn copy_user_string(dst: *mut c_char, src: *const c_char, max_len: usize) -> c_int {
    unsafe {
        if max_len == 0 || !is_valid_user_range(src as *const c_void, 1) {
            return -1;
        }
        for i in 0..(max_len - 1) {
            let src_i = src.add(i);
            if !is_valid_user_range(src_i as *const c_void, 1) {
                return -1;
            }
            let ch = *src_i;
            *dst.add(i) = ch;
            if ch == 0 {
                return 0;
            }
        }
        *dst.add(max_len - 1) = 0;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_sleep(time: c_ulong) -> c_int {
    unsafe {
        get_system_cr3();
        go_to_sleep((time.wrapping_mul(1000)) as c_int);
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_usleep(time: c_ulong) -> c_int {
    unsafe {
        get_system_cr3();
        go_to_sleep(time as c_int);
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn do_putchar(_ch: c_char) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn do_getchar(_block: c_int) -> c_char {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_geterreur(dest: *mut c_char) -> c_int {
    unsafe {
        if !is_valid_user_range(dest as *const c_void, 500) {
            return -1;
        }
        get_system_cr3();
        let pid = (*current).pid;
        get_user_cr3();
        get_erreur(dest, pid);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_console_create() -> c_int {
    unsafe {
        get_system_cr3();
        let i = add_console();
        set_owner(i, (*current).uid);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_console_destroy(console: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if (*current).uid != 0 && (*current).uid != get_owner(console) {
            get_user_cr3();
            return -1;
        }
        let i = del_console(console);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_exec(file: *const c_char, console: c_int, block: c_int) -> c_int {
    let mut local_name: [c_char; 256] = [0; 256];
    unsafe {
        if copy_user_string(local_name.as_mut_ptr(), file, local_name.len()) != 0 {
            return -1;
        }
        get_system_cr3();
        let pid = fork_exec(local_name.as_ptr(), console, block);
        get_user_cr3();
        pid
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_exit(ret: c_int) {
    unsafe {
        get_system_cr3();
        if (*current).wait_for_wait != 0
            && !(*current).parent.is_null()
            && (*(*current).parent).state != MORT
        {
            let parent = (*current).parent;
            (*current).ret_val = ret;

            mutex_lock((*parent).mutex_wait);
            let flags = irq_disable();
            if (*parent).state != MORT {
                (*parent).fils_waiting = current;
                (*parent).nb_fils -= 1;
                if (*parent).wait_fils == 1 {
                    mutex_unlock((*parent).mutex_wait2);
                }
                irq_restore(flags);
                mutex_lock((*parent).mutex_wait3);
            } else {
                irq_restore(flags);
                mutex_unlock((*parent).mutex_wait);
            }
        }
        process_exit(current);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_kill(pid: c_int) -> c_int {
    let mut ret: c_int = 0;
    unsafe {
        get_system_cr3();
        let p = get_process(pid);
        if p.is_null() {
            ret = -2;
        } else if (*current).uid != 0 && (*current).uid != (*p).uid {
            ret = -1;
        } else {
            process_exit(p);
        }
        get_user_cr3();
    }
    ret
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_getpid() -> c_int {
    unsafe {
        get_system_cr3();
        let i = (*current).pid;
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_getuid() -> c_int {
    unsafe {
        get_system_cr3();
        let i = (*current).uid;
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_setuid(uid: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if (*current).uid != 0 {
            get_user_cr3();
            return -1;
        }
        (*current).uid = uid;
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_addpriority(incr: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if (*current).uid != 0 && incr < 0 {
            get_user_cr3();
            return -1;
        }
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_mount(
    fs: *const c_char,
    _device: *const c_char,
    destination: *const c_char,
    _options: *const c_char,
) -> c_int {
    let mut fs_local: [c_char; 255] = [0; 255];
    let mut dest_local: [c_char; 255] = [0; 255];
    unsafe {
        if copy_user_string(fs_local.as_mut_ptr(), fs, fs_local.len()) != 0
            || copy_user_string(dest_local.as_mut_ptr(), destination, dest_local.len()) != 0
        {
            return -1;
        }
        get_system_cr3();
        let fs_mounted = get_fs_by_name(fs_local.as_ptr());
        if fs_mounted.is_null() {
            get_user_cr3();
            return -1;
        }
        let i = vfs_mount(dest_local.as_ptr(), fs_mounted, ptr::null_mut());
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_socket(typ: c_int, port: u16) -> c_int {
    unsafe {
        get_system_cr3();
        let i = socket_create(typ, port);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_open(file: *mut c_char, open_type: c_int) -> c_int {
    let mut local_name: [c_char; 256] = [0; 256];
    unsafe {
        if copy_user_string(local_name.as_mut_ptr(), file, local_name.len()) != 0 {
            return -1;
        }
        get_system_cr3();
        let mut i = get_first_libre((*current).fichier);
        if i == -1 {
            get_user_cr3();
            return -1;
        }
        let f = kalloc(size_of::<Fichier>() as c_int) as *mut Fichier;
        *(*current).fichier.add(i as usize) = f;
        if f.is_null() {
            get_user_cr3();
            return -1;
        }
        memset(f as *mut c_void, 0, size_of::<Fichier>());
        (*f).nb = i;
        (*f).owner = current;

        let j = vfs_open(f, local_name.as_ptr(), open_type);
        if j < 0 {
            kfree(f as *mut c_void);
            *(*current).fichier.add(i as usize) = ptr::null_mut();
            i = j;
        }
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_read(fd: c_int, dest: *mut c_char, nb: c_int) -> c_int {
    if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
        return -2;
    }
    if nb < 0 {
        return -1;
    }
    if nb == 0 {
        return 0;
    }
    unsafe {
        if !is_valid_user_range(dest as *const c_void, nb as usize) {
            return -1;
        }
        get_system_cr3();
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        let read_fn = match (*f).read {
            Some(func) => func,
            None => {
                get_user_cr3();
                return -3;
            }
        };
        let i = read_fn(dest, nb, f);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_write(fd: c_int, src: *mut c_char, nb: c_int) -> c_int {
    if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
        return -2;
    }
    if nb < 0 {
        return -1;
    }
    if nb == 0 {
        return 0;
    }
    unsafe {
        if !is_valid_user_range(src as *const c_void, nb as usize) {
            return -1;
        }
        get_system_cr3();
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        let write_fn = match (*f).write {
            Some(func) => func,
            None => {
                get_user_cr3();
                return -3;
            }
        };
        let i = write_fn(src, nb, f);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_seek(fd: c_int, deplac: c_int, mode: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
            get_user_cr3();
            return -2;
        }
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        if mode == 1 {
            (*f).pos = deplac;
        } else if mode == 2 {
            (*f).pos += deplac;
        } else if mode == 3 {
            (*f).pos = (*f).size - deplac;
        }
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_close(fd: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
            get_user_cr3();
            return -2;
        }
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        let close_fn = match (*f).close {
            Some(func) => func,
            None => {
                get_user_cr3();
                return -3;
            }
        };
        let i = close_fn(f);
        kfree(f as *mut c_void);
        *(*current).fichier.add(fd as usize) = ptr::null_mut();
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn do_pipe(_uid: c_int) -> c_int {
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_page_alloc(dest: *mut c_void) -> *mut c_void {
    unsafe {
        if !is_valid_user_range(dest, PAGE_SIZE) {
            return ptr::null_mut();
        }
        get_system_cr3();
        let cr3 = mm_get_cr3((*current).space) as *mut *mut u32;
        let addr = if page_alloc(cr3, dest) != 0 {
            2usize as *mut c_void
        } else {
            page_add_flags(cr3, dest, PG_TABLE_US as c_int);
            dest
        };
        get_user_cr3();
        addr
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_page_free(dest: *mut c_void) {
    unsafe {
        if !is_valid_user_range(dest, PAGE_SIZE) {
            return;
        }
        get_system_cr3();
        let cr3 = mm_get_cr3((*current).space) as *mut *mut u32;
        if page_used(cr3, dest) != 0 {
            page_free(cr3, dest);
        }
        get_user_cr3();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_page_partage(_clef: c_int, _dest: *mut c_void) -> *mut c_void {
    unsafe {
        get_system_cr3();
        printk(c"do_page_partage not implemented".as_ptr());
        get_user_cr3();
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_gettime() -> c_int {
    unsafe {
        get_system_cr3();
        let i = ((*current).utime / HZ) as c_int;
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_uptime() -> c_int {
    unsafe { (ptr::read_volatile(&raw const jiffies) / HZ) as c_int }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_P(s: *mut Semaphore) -> c_int {
    unsafe {
        if !is_valid_user_range(s as *const c_void, size_of::<Semaphore>()) {
            return -1;
        }
        let flags = irq_disable();
        if (*s).mutex > 0 {
            (*s).mutex -= 1;
            irq_restore(flags);
            0
        } else {
            let sid = (*s).sid;
            get_system_cr3();
            (*current).semaphore = sid;
            go_to_sleep(0);
            get_user_cr3();
            irq_restore(flags);
            0
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_V(s: *mut Semaphore) -> c_int {
    unsafe {
        if !is_valid_user_range(s as *const c_void, size_of::<Semaphore>()) {
            return -1;
        }
        let flags = irq_disable();
        (*s).mutex += 1;
        let val = (*s).mutex;
        let sid = (*s).sid;
        get_system_cr3();
        if val <= 1 {
            let mut buf = (*current).suiv;
            while buf != current {
                if (*buf).state == SLEEPING && (*buf).semaphore == sid {
                    wake_up(buf);
                    (*buf).semaphore = 0;
                    get_user_cr3();
                    (*s).mutex -= 1;
                    get_system_cr3();
                    break;
                }
                buf = (*buf).suiv;
            }
        }
        get_user_cr3();
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_fcntl(fd: c_int, cmd: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
            get_user_cr3();
            return -2;
        }
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        if (cmd & BLOCK_FLAG) != 0 {
            (*f).block = 1;
        } else {
            (*f).block = 0;
        }
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn do_file() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_get_free_sem() -> c_int {
    static mut SEM: c_int = 0;
    unsafe {
        SEM += 1;
        SEM
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_get_used_mem() -> c_int {
    unsafe {
        get_system_cr3();
        let used = (&raw const minfo).read().used_pages as c_int;
        get_user_cr3();
        used
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_get_processes(pi: *mut ProcInfo) -> c_int {
    unsafe {
        get_system_cr3();
        let flags = irq_disable();
        let mut p = current;
        let mut nb_proc: c_int = 1;
        loop {
            p = (*p).suiv;
            if p == current {
                break;
            }
            nb_proc += 1;
        }

        if pi.is_null() {
            irq_restore(flags);
            get_user_cr3();
            return nb_proc;
        }

        let total_bytes = match (nb_proc as usize).checked_mul(size_of::<ProcInfo>()) {
            Some(sz) => sz,
            None => {
                irq_restore(flags);
                get_user_cr3();
                return -1;
            }
        };

        if !is_valid_user_range(pi as *const c_void, total_bytes) {
            irq_restore(flags);
            get_user_cr3();
            return -1;
        }

        let tmp = kalloc(total_bytes as c_int) as *mut ProcInfo;
        if tmp.is_null() {
            irq_restore(flags);
            get_user_cr3();
            return -1;
        }

        let mut i: c_int = 0;
        p = current;
        loop {
            let slot = tmp.add(i as usize);
            (*slot).pid = (*p).pid;
            (*slot).uid = (*p).uid;
            (*slot).priority = (*p).priority;
            (*slot).time = ((*p).utime / HZ) as c_int;
            (*slot).console = (*p).console;
            (*slot).state = (*p).state;
            i += 1;
            p = (*p).suiv;
            if p == current || i >= nb_proc {
                break;
            }
        }
        irq_restore(flags);

        for j in 0..i {
            let pf = *tmp.add(j as usize);
            get_user_cr3();
            memcpy(
                pi.add(j as usize) as *mut c_void,
                (&raw const pf) as *const c_void,
                size_of::<ProcInfo>(),
            );
            get_system_cr3();
        }
        kfree(tmp as *mut c_void);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn do_wait_child() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_setxy(x: c_int, y: c_int) -> c_int {
    if !(0..=80).contains(&x) || !(0..=25).contains(&y) {
        return -1;
    }
    unsafe {
        get_system_cr3();
        set_console_xy((*current).console, x, y);
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_getconsole() -> c_int {
    unsafe {
        get_system_cr3();
        let c = (*current).console;
        get_user_cr3();
        c
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_wait(bloc: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        let flags = irq_disable();
        if bloc == 0 && (*current).fils_waiting.is_null() {
            irq_restore(flags);
            get_user_cr3();
            return 0x8000_0000u32 as c_int;
        }
        if !(*current).fils_waiting.is_null() {
            let i = (*(*current).fils_waiting).ret_val;
            (*current).fils_waiting = ptr::null_mut();
            irq_restore(flags);
            mutex_unlock((*current).mutex_wait3);
            mutex_unlock((*current).mutex_wait);
            get_user_cr3();
            return i;
        }
        if bloc == 1 && (*current).fils_waiting.is_null() {
            (*current).wait_fils = 1;
            mutex_lock((*current).mutex_wait2);
            let i = if !(*current).fils_waiting.is_null() {
                (*(*current).fils_waiting).ret_val
            } else {
                -1
            };
            (*current).fils_waiting = ptr::null_mut();
            (*current).wait_fils = 0;
            irq_restore(flags);
            mutex_unlock((*current).mutex_wait3);
            mutex_unlock((*current).mutex_wait);
            get_user_cr3();
            return i;
        }
        irq_restore(flags);
        get_user_cr3();
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_addip(
    namedev: *mut c_char,
    nameip: *mut c_char,
    id: c_int,
    ip: c_uint,
) -> c_int {
    let mut buf: [c_char; 50] = [0; 50];
    let mut buf2: [c_char; 50] = [0; 50];
    unsafe {
        if copy_user_string(buf.as_mut_ptr(), namedev, buf.len()) != 0
            || copy_user_string(buf2.as_mut_ptr(), nameip, buf2.len()) != 0
        {
            return -1;
        }
        get_system_cr3();
        let i = do_add_ip(buf.as_mut_ptr(), buf2.as_mut_ptr(), id, ip);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_rawip(_ip: c_int, _data: *mut c_char, _length: c_int) -> c_int {
    unsafe {
        get_system_cr3();
        if (*current).uid == 0 {
            printk(c"Ecriture du paquet\n".as_ptr());
            get_user_cr3();
            return 1;
        }
        get_user_cr3();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_ioctl(fd: c_int, call: c_int, param: *mut c_void) -> c_int {
    if fd < 0 || fd > ((NB_FICHIER as c_int) - 1) {
        return -2;
    }
    unsafe {
        get_system_cr3();
        let f = *(*current).fichier.add(fd as usize);
        if f.is_null() {
            get_user_cr3();
            return -2;
        }
        let ioctl_fn = match (*f).ioctl {
            Some(func) => func,
            None => {
                get_user_cr3();
                return -3;
            }
        };
        let i = ioctl_fn(call, param, f);
        get_user_cr3();
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_keymap(
    min: *mut c_char,
    maj: *mut c_char,
    altg: *mut c_char,
) -> c_int {
    unsafe {
        if !is_valid_user_range(min as *const c_void, 128)
            || !is_valid_user_range(maj as *const c_void, 128)
            || !is_valid_user_range(altg as *const c_void, 128)
        {
            return -1;
        }
        load_keymap(min, maj, altg)
    }
}
