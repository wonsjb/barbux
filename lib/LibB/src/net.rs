use core::ffi::{c_char, c_int, c_uint};
use core::mem::size_of;

use crate::syscall::{sys_addip, sys_netraw, sys_socket};
use crate::vsprintf::sprintf;

pub const UDP: c_int = 10;
pub const TCP_CLIENT: c_int = 11;
pub const TCP_SERVEUR: c_int = 12;

#[repr(C)]
pub struct PaquetUdp {
    pub taille: u16,
    pub port: u16,
    pub ip: u32,
    pub data: [c_char; 4],
}

const _: () = {
    assert!(size_of::<PaquetUdp>() == 12);
};

#[unsafe(no_mangle)]
pub unsafe extern "C" fn netraw(ip: c_int, data: *const c_char, length: c_int) -> c_int {
    unsafe { sys_netraw(ip, data, length) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn socket(typ: c_int, port: u16) -> c_int {
    unsafe { sys_socket(typ, port) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_ip(
    namedev: *const c_char,
    nameip: *const c_char,
    id: c_int,
    ip: c_uint,
) -> c_int {
    unsafe { sys_addip(namedev, nameip, id, ip) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn inet_ntoa(ip: c_uint, buf: *mut c_char) -> *mut c_char {
    unsafe {
        sprintf(
            buf,
            c"%d.%d.%d.%d".as_ptr(),
            (ip & 0xff) as c_int,
            ((ip >> 8) & 0xff) as c_int,
            ((ip >> 16) & 0xff) as c_int,
            ((ip >> 24) & 0xff) as c_int,
        );
    }
    buf
}
