use core::ffi::{c_char, c_int, c_void};
use core::mem::size_of;

use crate::c_ulong;
use crate::syscall::{
    sys_addpriority, sys_exec, sys_exit, sys_geterreur, sys_getpid, sys_getprocesses, sys_getuid,
    sys_kill, sys_setuid, sys_sleep, sys_usleep, sys_wait, sys_wait_child,
};

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ProcInfo {
    pub pid: c_int,
    pub uid: c_int,
    pub priority: c_int,
    pub time: c_int,
    pub console: c_int,
    pub state: c_int,
}

const _: () = {
    assert!(size_of::<ProcInfo>() == 24);
};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn exec(file: *const c_char, console: c_int, block: c_int) -> c_int {
    unsafe { sys_exec(file, console, block) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn quit() -> c_int {
    unsafe { sys_exit(0) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn exit(ret: c_int) {
    unsafe {
        sys_exit(ret);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kill(pid: c_int) -> c_int {
    unsafe { sys_kill(pid) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn sleep(sec: c_int) -> c_int {
    unsafe { sys_sleep(sec as c_ulong) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn usleep(usec: c_int) -> c_int {
    unsafe { sys_usleep(usec as c_ulong) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn geterreur(erreur: *mut c_char) -> c_int {
    unsafe { sys_geterreur(erreur) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getpid() -> c_int {
    unsafe { sys_getpid() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getuid() -> c_int {
    unsafe { sys_getuid() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setuid(uid: c_int) -> c_int {
    unsafe { sys_setuid(uid) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn addpriority(incr: c_int) -> c_int {
    unsafe { sys_addpriority(incr) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn getprocesses(pi: *mut ProcInfo) -> c_int {
    unsafe { sys_getprocesses(pi as *mut c_void) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wait_child() -> c_int {
    unsafe { sys_wait_child() }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wait() -> c_int {
    unsafe { sys_wait(1) }
}
