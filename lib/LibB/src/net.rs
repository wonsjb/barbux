use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::size_of;

use crate::file::ioctl;
use crate::syscall::{sys_addip, sys_netraw, sys_socket};
use crate::vsprintf::sprintf;

pub const UDP: c_int = 10;
pub const TCP_CLIENT: c_int = 11;
pub const TCP_SERVEUR: c_int = 12;
pub const TCP_ACCEPT: c_int = 20;
pub const TCP_CONNECT: c_int = 21;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct TcpAddr {
    pub ip: u32,
    pub port: u16,
    pub _pad: u16,
}

const _: () = {
    assert!(size_of::<TcpAddr>() == 8);
};

#[inline]
pub const fn ipv4(a: u8, b: u8, c: u8, d: u8) -> u32 {
    u32::from_le_bytes([a, b, c, d])
}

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
pub unsafe extern "C" fn tcp_accept(listen_fd: c_int, peer: *mut TcpAddr) -> c_int {
    unsafe { ioctl(listen_fd, TCP_ACCEPT, peer as *mut c_void) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tcp_connect(fd: c_int, ip: c_uint, port: u16) -> c_int {
    let mut addr = TcpAddr { ip, port, _pad: 0 };
    unsafe { ioctl(fd, TCP_CONNECT, (&raw mut addr) as *mut c_void) }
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
