use core::cmp::min;
use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::size_of;
use core::ptr;

use crate::arch::x86_32::{get_system_cr3, irq_disable, irq_restore, set_cr3};
use crate::drivers::console::printk;
use crate::drivers::net::ip::{get_ip_dev, send_over_ip};
use crate::ffi::{
    EnteteUdp, Fichier, IpDev, PaquetUdp, UdpRequest, UdpSocket, ONE_READ, UDP_PROTOCOL,
};
use crate::klib::file::{creer_file, destroy_file, file_read, file_write};
use crate::klib::mem::memcpy;
use crate::mm::kalloc::{kalloc, kfree};
use crate::mm::memzone::mm_get_phys_cr3;
use crate::scheduler::current;

#[inline]
fn htons(port: u16) -> u16 {
    port.swap_bytes()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn udp_dump(buffer: *mut c_char) {
    unsafe {
        let buf = buffer as *const EnteteUdp;
        printk(
            c"Paquet udp: from %d to %d, taille %d ck %d\n".as_ptr(),
            htons((*buf).port_source) as c_int,
            htons((*buf).port_dest) as c_int,
            htons((*buf).longueur) as c_int,
            htons((*buf).checksum) as c_int,
        );
    }
}

static mut LIST_UDP_REQUEST: *mut UdpRequest = ptr::null_mut();
static mut NB_UDP_DROP: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_list_udp_request() -> c_int {
    unsafe {
        LIST_UDP_REQUEST = ptr::null_mut();
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_udp_request(token: *mut UdpRequest) -> c_int {
    unsafe {
        let flags = irq_disable();
        (*token).next = LIST_UDP_REQUEST;
        LIST_UDP_REQUEST = token;
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn remove_udp_request(token: *mut UdpRequest) -> c_int {
    unsafe {
        let flags = irq_disable();
        let mut tmp = LIST_UDP_REQUEST;
        let mut tmp2: *mut UdpRequest = ptr::null_mut();
        while !tmp.is_null() {
            if tmp == token {
                if tmp2.is_null() {
                    LIST_UDP_REQUEST = (*tmp).next;
                } else {
                    (*tmp2).next = (*tmp).next;
                }
                irq_restore(flags);
                return 0;
            }
            tmp2 = tmp;
            tmp = (*tmp).next;
        }
        irq_restore(flags);
    }
    -1
}

unsafe fn get_udp_request(port: u16) -> *mut UdpRequest {
    unsafe {
        let mut tmp = LIST_UDP_REQUEST;
        while !tmp.is_null() {
            if (*tmp).port == port {
                return tmp;
            }
            tmp = (*tmp).next;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn new_udp(
    buf: *mut u8,
    taille: c_int,
    _dev: *mut IpDev,
    ipsource: c_uint,
) -> c_int {
    if taille < 8 {
        return -1;
    }

    unsafe {
        let entete = buf as *mut EnteteUdp;
        (*entete).checksum = 0;
        let ulen = htons((*entete).longueur);
        if (ulen as c_int) < 8 || (ulen as c_int) > taille {
            return -1;
        }

        let flags = irq_disable();
        let req = get_udp_request(htons((*entete).port_dest));
        if req.is_null() {
            NB_UDP_DROP += 1;
            let drops = NB_UDP_DROP;
            irq_restore(flags);
            printk(c"dropped ... (%d times)\n".as_ptr(), drops);
            return -1;
        }

        let paquet = kalloc((size_of::<PaquetUdp>() + (ulen as usize) - 8) as c_int) as *mut PaquetUdp;
        if paquet.is_null() {
            irq_restore(flags);
            return -1;
        }

        (*paquet).taille = ulen - 8;
        (*paquet).port = htons((*entete).port_source);
        (*paquet).ip = ipsource;

        memcpy(
            (*paquet).data.as_mut_ptr() as *mut c_void,
            buf.add(8) as *const c_void,
            (ulen - 8) as usize,
        );
        file_write((*(*req).sock).file_udp, paquet as *mut c_void);
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_udp() -> c_int {
    unsafe {
        NB_UDP_DROP = 0;
        init_list_udp_request();
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn kill_udp() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn read_udp(dest: *mut c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    let mut rw_buffer = [0u8; 256];
    unsafe {
        let sock = (*fich).data as *mut UdpSocket;
        let paquet = file_read((*sock).file_udp) as *mut PaquetUdp;
        if paquet.is_null() {
            return 0;
        }

        let mut i = min(
            nb,
            (size_of::<PaquetUdp>() - 4 + ((*paquet).taille as usize)) as c_int,
        );
        let buf = paquet as *const u8;
        let mut pos: usize = 0;

        while i > 0 {
            let j = min(i, 256) as usize;
            memcpy(
                rw_buffer.as_mut_ptr() as *mut c_void,
                buf.add(pos) as *const c_void,
                j,
            );
            set_cr3(mm_get_phys_cr3((*current).space));
            memcpy(
                dest.add(pos) as *mut c_void,
                rw_buffer.as_ptr() as *const c_void,
                j,
            );
            get_system_cr3();
            i -= j as c_int;
            pos += j;
        }

        kfree(paquet as *mut c_void);
        pos as c_int
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn write_udp(dest: *const c_char, nb: c_int, fich: *mut Fichier) -> c_int {
    if nb < 0 || nb > (0x10000 - size_of::<EnteteUdp>()) as c_int {
        return -1;
    }

    let mut rw_buffer = [0u8; 256];
    unsafe {
        let paquet = dest as *const PaquetUdp;
        let sock = (*fich).data as *mut UdpSocket;

        set_cr3(mm_get_phys_cr3((*current).space));
        let port = htons(ptr::read_volatile(&raw const (*paquet).port));
        let ip = ptr::read_volatile(&raw const (*paquet).ip);
        let _ck = ptr::read_volatile(&raw const (*paquet).taille);
        get_system_cr3();

        let buffer = (*sock).buffer;
        let entete = buffer as *mut EnteteUdp;
        (*entete).port_source = htons((*(*sock).request).port);
        (*entete).port_dest = port;
        (*entete).longueur = htons((nb + 8) as u16);
        (*entete).checksum = 0;

        let mut i = nb;
        let mut pos: usize = 0;
        let payload_src = (*paquet).data.as_ptr() as *const u8;
        while i > 0 {
            let j = min(256, i) as usize;
            set_cr3(mm_get_phys_cr3((*current).space));
            memcpy(
                rw_buffer.as_mut_ptr() as *mut c_void,
                payload_src.add(pos) as *const c_void,
                j,
            );
            get_system_cr3();
            memcpy(
                buffer.add(size_of::<EnteteUdp>() + pos) as *mut c_void,
                rw_buffer.as_ptr() as *const c_void,
                j,
            );
            i -= j as c_int;
            pos += j;
        }

        let ipdev = get_ip_dev(ip);
        if ipdev.is_null() {
            return -1;
        }
        send_over_ip(ipdev, nb + 8, buffer, UDP_PROTOCOL, ip);
    }
    nb
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn close_udp(fich: *mut Fichier) -> c_int {
    unsafe {
        let sock = (*fich).data as *mut UdpSocket;
        let req = (*sock).request;
        remove_udp_request(req);
        kfree(req as *mut c_void);
        kfree((*sock).buffer as *mut c_void);
        destroy_file((*sock).file_udp);
        kfree(sock as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn ioctl_udp(_call: c_int, _param: *mut c_void, _fich: *mut Fichier) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn open_sock_udp(fich: *mut Fichier, port: u16) -> c_int {
    unsafe {
        let sock = kalloc(size_of::<UdpSocket>() as c_int) as *mut UdpSocket;
        (*fich).read = Some(read_udp);
        (*fich).write = Some(write_udp);
        (*fich).close = Some(close_udp);
        (*fich).ioctl = Some(ioctl_udp);
        (*sock).file_udp = creer_file(ONE_READ, 0);
        (*fich).data = sock as *mut c_void;
        let req = kalloc(size_of::<UdpRequest>() as c_int) as *mut UdpRequest;
        (*req).port = port;
        (*req).dev = ptr::null_mut();
        (*req).sock = sock;
        (*sock).request = req;
        (*sock).buffer = kalloc(0x10000) as *mut u8;
        add_udp_request(req);
    }
    0
}
