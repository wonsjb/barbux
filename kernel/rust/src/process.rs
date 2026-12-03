use core::arch::asm;
use core::ffi::{c_int, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{init_hardware_context, irq_disable, irq_restore};
use crate::drivers::console::printk;
use crate::ffi::{
    c_ulong, Process, ProcMem, ProcessContext, HZ, KSTACK_SZ, LOCKED, MORT, PAGE_SIZE, RUNNING,
    SLEEPING, STOPPED, UNINTERRUPTIBLE, UNLOCKED,
};
use crate::fs::fichier::detruire_fichier;
use crate::klib::file::file_remove;
use crate::klib::mem::{memcpy, memset};
use crate::klib::mutex::{mutex_destroy, mutex_init};
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::{init_proc0_space, mm_delete_space, mm_get_cr3};
use crate::mm::pagination::{page_unmap, page_used};
use crate::panic::panic;
use crate::scheduler::{current, jiffies, kschedule};

const fn zero_process() -> Process {
    Process {
        context: ProcessContext { esp: 0 },
        stack: 0,
        kernel: 0,
        pid: 0,
        uid: 0,
        priority: 0,
        prev: ptr::null_mut(),
        suiv: ptr::null_mut(),
        state: 0,
        ttl: 0,
        tts: 0,
        utime: 0,
        stime: 0,
        timeout: 0,
        console: 0,
        meminfo: ptr::null_mut(),
        fichier: ptr::null_mut(),
        semaphore: 0,
        vengence: None,
        parent: ptr::null_mut(),
        signal_parent: 0,
        implant: ProcMem {
            code: ptr::null_mut(),
            constdata: ptr::null_mut(),
            env: ptr::null_mut(),
            pile: ptr::null_mut(),
            data: ptr::null_mut(),
        },
        nb_fils: 0,
        fils_waiting: ptr::null_mut(),
        wait_fils: 0,
        mutex_wait: ptr::null_mut(),
        mutex_wait2: ptr::null_mut(),
        mutex_wait3: ptr::null_mut(),
        ret_val: 0,
        wait_for_wait: 0,
        value: ptr::null_mut(),
        space: ptr::null_mut(),
        fifo: ptr::null_mut(),
        _errno: 0,
        error_desc: ptr::null_mut(),
    }
}

#[unsafe(no_mangle)]
pub static mut _proc0: Process = zero_process();

#[unsafe(no_mangle)]
pub static mut proc0: *mut Process = ptr::null_mut();

static mut REAPER_PROC: *mut Process = ptr::null_mut();
static mut REAPERS_LIST: *mut Process = ptr::null_mut();

unsafe fn get_free_kernel_pid(av: &mut *mut Process) -> c_int {
    unsafe {
        let mut p = proc0;
        while (*p).suiv != proc0 && (*p).pid < 100 && (*p).pid == (*(*p).suiv).pid - 1 {
            p = (*p).suiv;
        }
        if (*p).pid == 99 {
            panic(c"out of free kthread pid".as_ptr());
        }
        *av = p;
        (*p).pid + 1
    }
}

unsafe fn get_free_user_pid(av: &mut *mut Process) -> c_int {
    unsafe {
        let mut p = proc0;
        while (*p).suiv != proc0 && (*p).pid < 99 {
            p = (*p).suiv;
        }
        while (*p).suiv != proc0 && (*p).pid == (*(*p).suiv).pid - 1 {
            p = (*p).suiv;
        }
        *av = p;
        if (*p).pid < 100 {
            100
        } else {
            (*p).pid + 1
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_process(pid: c_int) -> *mut Process {
    unsafe {
        let mut p = (*proc0).suiv;
        while p != proc0 {
            if (*p).pid == pid {
                return p;
            }
            p = (*p).suiv;
        }
        ptr::null_mut()
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn create_process(kernel: c_int) -> *mut Process {
    unsafe {
        let tmp = kalloc(size_of::<Process>() as c_int) as *mut Process;
        if tmp.is_null() {
            return ptr::null_mut();
        }

        let kstack = kalloc(KSTACK_SZ as c_int);
        if kstack.is_null() {
            kfree(tmp as *mut c_void);
            return ptr::null_mut();
        }

        let flags = irq_disable();
        let mut av: *mut Process = ptr::null_mut();
        let pid = if kernel == 1 {
            get_free_kernel_pid(&mut av)
        } else {
            get_free_user_pid(&mut av)
        };

        memcpy(tmp as *mut c_void, current as *const c_void, size_of::<Process>());

        (*tmp).state = STOPPED;
        (*tmp).pid = pid;
        (*tmp).utime = 0;
        (*tmp).stime = 0;
        (*tmp).prev = av;
        (*tmp).suiv = (*av).suiv;
        (*(*av).suiv).prev = tmp;
        (*av).suiv = tmp;
        (*tmp).kernel = kernel;
        (*tmp).fifo = ptr::null_mut();
        (*tmp).error_desc = ptr::null_mut();
        (*tmp)._errno = 0;
        (*tmp).fichier = ptr::null_mut();
        (*tmp).space = ptr::null_mut();
        (*tmp).parent = ptr::null_mut();
        (*tmp).signal_parent = 0;
        (*tmp).semaphore = 0;
        (*tmp).nb_fils = 0;
        (*tmp).fils_waiting = ptr::null_mut();
        (*tmp).wait_fils = 0;
        (*tmp).wait_for_wait = 0;
        (*tmp).mutex_wait = ptr::null_mut();
        (*tmp).mutex_wait2 = ptr::null_mut();
        (*tmp).mutex_wait3 = ptr::null_mut();
        (*tmp).value = ptr::null_mut();
        (*tmp).timeout = 0;
        (*tmp).tts = 0;
        (*tmp).ttl = (*tmp).priority;
        (*tmp).stack = (kstack as usize as u32).wrapping_add(KSTACK_SZ);

        irq_restore(flags);
        tmp
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn process_exit(p: *mut Process) {
    unsafe {
        if p.is_null() || p == proc0 {
            return;
        }

        printk(c"process_exit(): terminating PID %d\n".as_ptr(), (*p).pid);

        let flags = irq_disable();
        (*p).state = MORT;
        (*(*p).prev).suiv = (*p).suiv;
        (*(*p).suiv).prev = (*p).prev;

        let mut child = (*proc0).suiv;
        while child != proc0 {
            if (*child).parent == p {
                (*child).parent = proc0;
                (*child).signal_parent = 0;
                (*child).wait_for_wait = 0;
            }
            child = (*child).suiv;
        }
        irq_restore(flags);

        if !(*p).fifo.is_null() {
            file_remove((*p).fifo, p);
        }
        if !(*p).error_desc.is_null() {
            kfree((*p).error_desc as *mut c_void);
            (*p).error_desc = ptr::null_mut();
        }
        if (*p).kernel == 0 {
            detruire_fichier(p);
        }

        let flags2 = irq_disable();

        if (*p).signal_parent != 0 && !(*p).parent.is_null() && (*(*p).parent).state != MORT {
            wake_up((*p).parent);
        }

        (*p).prev = ptr::null_mut();
        (*p).suiv = REAPERS_LIST;
        if !(*p).suiv.is_null() {
            (*(*p).suiv).prev = p;
        }
        REAPERS_LIST = p;

        if !REAPER_PROC.is_null() {
            wake_up(REAPER_PROC);
        }

        if p == current {
            kschedule();
        }

        irq_restore(flags2);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn proc0_init() {
    unsafe {
        proc0 = &raw mut _proc0;
        current = proc0;

        memset(proc0 as *mut c_void, 0, size_of::<Process>());

        (*proc0).kernel = 1;
        (*proc0).uid = 0;
        (*proc0).pid = 0;
        (*proc0).priority = 1;
        (*proc0).utime = 0;
        (*proc0).stime = 0;
        (*proc0).ttl = 1;
        (*proc0).semaphore = 0;
        (*proc0).state = RUNNING;
        (*proc0).prev = proc0;
        (*proc0).suiv = proc0;
        (*proc0).fichier = ptr::null_mut();
        (*proc0).wait_fils = 0;
        (*proc0).wait_for_wait = 0;
        (*proc0).nb_fils = 0;
        (*proc0).fils_waiting = ptr::null_mut();
        mutex_init(&raw mut (*proc0).mutex_wait, UNLOCKED);
        mutex_init(&raw mut (*proc0).mutex_wait2, LOCKED);
        mutex_init(&raw mut (*proc0).mutex_wait3, LOCKED);
        (*proc0).space = init_proc0_space();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kernel_thread(func: unsafe extern "C" fn()) -> c_int {
    unsafe {
        let flags = irq_disable();
        let p = create_process(1);
        if p.is_null() {
            irq_restore(flags);
            return -1;
        }

        (*p).parent = current;
        (*p).signal_parent = 0;
        (*p).semaphore = 0;
        (*p).priority = 50;
        (*p).fichier = ptr::null_mut();
        (*p).wait_fils = 0;
        (*p).wait_for_wait = 0;
        (*p).nb_fils = 0;
        (*p).fils_waiting = ptr::null_mut();
        mutex_init(&raw mut (*p).mutex_wait, UNLOCKED);
        mutex_init(&raw mut (*p).mutex_wait2, LOCKED);
        mutex_init(&raw mut (*p).mutex_wait3, LOCKED);
        (*p).space = (*proc0).space;

        (*current).nb_fils += 1;

        init_hardware_context(p, func as usize as u32, 0);

        (*p).state = RUNNING;
        printk(c"Process nb %d is alive...\n".as_ptr(), (*p).pid);

        irq_restore(flags);
        (*p).pid
    }
}

unsafe extern "C" fn reaper_thread() {
    unsafe {
        loop {
            let flags = irq_disable();
            while REAPERS_LIST.is_null() {
                go_to_sleep(0);
            }
            let p = REAPERS_LIST;
            REAPERS_LIST = (*p).suiv;
            if !REAPERS_LIST.is_null() {
                (*REAPERS_LIST).prev = ptr::null_mut();
            }
            irq_restore(flags);

            if (*p).kernel == 0 && !(*p).space.is_null() && (*p).space != (*proc0).space {
                let mut e = ((*p).stack.wrapping_sub(KSTACK_SZ)) & 0xffff_f000;
                let cr3 = mm_get_cr3((*p).space) as *mut *mut u32;
                while e < (*p).stack {
                    if page_used(cr3, e as *mut c_void) != 0 {
                        page_unmap(cr3, e as *mut c_void);
                    }
                    e = e.wrapping_add(PAGE_SIZE as u32);
                }
                mm_delete_space((*p).space);
            }

            if !(*p).mutex_wait.is_null() {
                mutex_destroy((*p).mutex_wait);
            }
            if !(*p).mutex_wait2.is_null() {
                mutex_destroy((*p).mutex_wait2);
            }
            if !(*p).mutex_wait3.is_null() {
                mutex_destroy((*p).mutex_wait3);
            }
            if (*p).stack != 0 {
                kfree(((*p).stack.wrapping_sub(KSTACK_SZ)) as *mut c_void);
            }
            kfree(p as *mut c_void);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn reaper_init() {
    unsafe {
        REAPERS_LIST = ptr::null_mut();
        REAPER_PROC = ptr::null_mut();
        let pid = kernel_thread(reaper_thread);
        REAPER_PROC = get_process(pid);
    }
}

unsafe fn sleep(timeout: c_int, state: c_int) -> c_int {
    unsafe {
        let flags = irq_disable();

        if current == proc0 {
            panic(c"sleep(): idle process trying to sleep!".as_ptr());
        }
        if (*current).tts != 0 {
            panic(
                c"sleep(): tts of running process should be 0! (current->tts = %d)".as_ptr(),
                (*current).tts,
            );
        }

        (*current).state = state;
        if timeout > 0 {
            let mut ticks = ((timeout as c_ulong).wrapping_mul(HZ).wrapping_add(999)) / 1000;
            if ticks == 0 {
                ticks = 1;
            }
            let now = ptr::read_volatile(&raw const jiffies);
            let mut target = now.wrapping_add(ticks);
            if target == 0 {
                target = 1;
            }
            (*current).tts = target;
        }
        (*current).timeout = 0;

        kschedule();

        let ret = (*current).timeout;
        (*current).timeout = 0;
        irq_restore(flags);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn go_to_sleep(timeout: c_int) -> c_int {
    unsafe { sleep(timeout, SLEEPING) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn go_to_sleep_value(timeout: c_int, p_value: *mut *mut c_void) -> c_int {
    unsafe {
        let ret = go_to_sleep(timeout);
        *p_value = (*current).value;
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn uninterruptible_sleep(timeout: c_int) {
    unsafe {
        if timeout <= 0 {
            panic(
                c"uninterruptible_sleep(): 0 or less value would make process sleep forever!"
                    .as_ptr(),
            );
        }
        sleep(timeout, UNINTERRUPTIBLE);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wake_up(p: *mut Process) {
    if p.is_null() {
        return;
    }
    unsafe {
        let flags = irq_disable();
        if (*p).state == SLEEPING {
            (*p).state = RUNNING;
            (*p).tts = 0;
        }
        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wake_up_value(p: *mut Process, value: *mut c_void) {
    if p.is_null() {
        return;
    }
    unsafe {
        let flags = irq_disable();
        if (*p).state == SLEEPING {
            (*p).value = value;
            (*p).state = RUNNING;
            (*p).tts = 0;
        }
        irq_restore(flags);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wake(pid: c_int) {
    unsafe {
        let p = get_process(pid);
        if !p.is_null() {
            wake_up(p);
        }
    }
}

static mut LOOPS_PER_SEC: c_ulong = 1 << 12;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn arch_loop_delay(loop_cnt: c_ulong) {
    unsafe {
        asm!(
            "jmp 1f",
            ".align 16",
            "1: jmp 2f",
            ".align 16",
            "2: decl %eax",
            "jns 2b",
            inlateout("eax") loop_cnt => _,
            options(att_syntax, nomem, nostack)
        );
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn udelay(_usecs: c_ulong) {
    let _ = unsafe { LOOPS_PER_SEC };
}
