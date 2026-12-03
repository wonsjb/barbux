use core::ffi::{c_int, c_uint, c_void};
use core::ptr;

use crate::drivers::console::printk;
use crate::drivers::net::ip::add_to_ip;
use crate::ffi::{IpDev, ICMP_PROTOCOL};
use crate::klib::mem::memcpy;

pub unsafe fn inet_cksum(addr: *const u8, mut nleft: usize) -> u16 {
    let mut sum: u32 = 0;
    let mut w = addr;

    unsafe {
        while nleft > 1 {
            sum += ptr::read_unaligned(w as *const u16) as u32;
            w = w.add(2);
            nleft -= 2;
        }
        if nleft == 1 {
            sum += (*w) as u32;
        }
    }

    sum = (sum >> 16) + (sum & 0xffff);
    sum += sum >> 16;
    (!sum) as u16
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn new_icmp(
    buf: *mut u8,
    taille: c_int,
    dev: *mut IpDev,
    ipsource: c_int,
) -> c_int {
    if taille < 8 {
        return 0;
    }

    unsafe {
        let typ = *buf;
        let mut chks: u16 = 0;
        memcpy(
            (&raw mut chks) as *mut c_void,
            buf.add(2) as *const c_void,
            2,
        );
        *buf.add(2) = 0;
        *buf.add(3) = 0;

        if chks == inet_cksum(buf, taille as usize) {
            match typ {
                8 => {
                    *buf = 0;
                    let ck = inet_cksum(buf, taille as usize);
                    memcpy(
                        buf.add(2) as *mut c_void,
                        (&raw const ck) as *const c_void,
                        2,
                    );
                    add_to_ip(dev, taille, buf, ICMP_PROTOCOL, ipsource as c_uint);
                }
                0 => {
                    printk(c"Echo reply\n".as_ptr());
                }
                _ => {
                    printk(c"Other ICMP message\n".as_ptr());
                }
            }
        }
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn init_icmp() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn kill_icmp() -> c_int {
    0
}
