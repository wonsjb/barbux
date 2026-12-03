use core::cmp::min;
use core::ffi::{c_char, c_int, c_uint, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::drivers::console::printk;
use crate::drivers::net::arp::ip2mac;
use crate::drivers::net::icmp::{inet_cksum, init_icmp, kill_icmp, new_icmp};
use crate::drivers::net::netcore::{get_eth_by_name, res_to_intel, send_paquet};
use crate::drivers::net::socket::socket_create;
use crate::drivers::net::tcp::{init_tcp, kill_tcp, new_tcp};
use crate::drivers::net::udp::{init_udp, kill_udp, new_udp};
use crate::ffi::{
    EthDev, FileStruct, IpDev, PaquetIp, Process, ICMP_PROTOCOL, ONE_READ, TCP_PROTOCOL,
    UDP_PROTOCOL,
};
use crate::klib::file::{creer_file, defiler, dernier, enfiler, file_read, file_vide, file_write};
use crate::klib::mem::memcpy;
use crate::list::c_strncpy;
use crate::mm::kalloc::{kalloc, kfree};
use crate::process::{go_to_sleep, kernel_thread, wake};

const IP_FREE: c_char = 0;
const IP_USED: c_char = 1;

#[repr(C)]
struct DemandeIp {
    dev: *mut IpDev,
    taille: c_int,
    buf: *mut u8,
    protocole: c_int,
    ip: c_uint,
}

#[repr(C)]
pub struct IpRecv {
    hdev: *mut EthDev,
    buf: *mut u8,
}

static mut PID_GESTION_IP: c_int = 0;
static mut PID_GESTION_IP_RECV: c_int = 0;
static mut FILE_IP: *mut FileStruct = ptr::null_mut();
static mut FILE_IP_RECV: *mut FileStruct = ptr::null_mut();
static mut BUFFER_IP: *mut u8 = ptr::null_mut();
static mut VIL_HACK: *mut IpDev = ptr::null_mut();

static mut IP_BUFFER_PTRS: *mut *mut u8 = ptr::null_mut();
static mut STATE_IP_BUFFER: *mut c_char = ptr::null_mut();
static mut IP_RECV: *mut IpRecv = ptr::null_mut();
static mut NB_IP_BUFFER: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn is_ip(buf: *mut u8) -> c_int {
    unsafe { ((*buf.add(16) == 0x08) && (*buf.add(17) == 0x00)) as c_int }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn taille_ip(buf: *mut u8) -> c_int {
    unsafe {
        let mut i = (((*buf.add(20) as u16) << 8) + (*buf.add(21) as u16)) as c_int;
        i += 6 + 6 + 2 + 4;
        i
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn compare_str_int(ip1: *mut u8, ip2: c_uint) -> c_int {
    unsafe {
        let i = get_ip_int(
            *ip1 as c_int,
            *ip1.add(1) as c_int,
            *ip1.add(2) as c_int,
            *ip1.add(3) as c_int,
        );
        (i == ip2) as c_int
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip_str_to_int(ip: *mut u8) -> c_uint {
    unsafe {
        get_ip_int(
            *ip as c_int,
            *ip.add(1) as c_int,
            *ip.add(2) as c_int,
            *ip.add(3) as c_int,
        )
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn is_attached(dev: *mut EthDev, ip: c_int) -> c_int {
    unsafe {
        if dev.is_null() || (*dev).ip.is_null() {
            return 0;
        }
        ((*(*dev).ip).ip == (ip as c_uint)) as c_int
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_device(dev: *mut EthDev, _ip: c_int) -> *mut IpDev {
    unsafe { (*dev).ip }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_dev_to_ip(hdev: *mut EthDev, idev: *mut IpDev) -> c_int {
    unsafe {
        (*hdev).ip = idev;
        (*idev).eth = hdev;
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_ip_dev(_ip: c_uint) -> *mut IpDev {
    unsafe { VIL_HACK }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip_create(ip: c_uint, name: *mut c_char) -> *mut IpDev {
    unsafe {
        let dev = kalloc(size_of::<IpDev>() as c_int) as *mut IpDev;
        (*dev).ip = ip;
        c_strncpy((*dev).name.as_mut_ptr(), name, 49);
        if ip != get_ip_int(127, 0, 0, 1) {
            VIL_HACK = dev;
        }
        dev
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip_destroy(device: *mut IpDev) -> c_int {
    unsafe {
        kfree(device as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn routage_ip(_buf: *mut u8, _hdev: *mut EthDev) -> c_int {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip_new(hdev: *mut EthDev, buf: *mut u8) -> c_int {
    unsafe {
        let buf_ip = buf as *mut PaquetIp;
        let ip_dest = (*buf_ip).ip_dest;
        let taille = res_to_intel((*buf_ip).lg_totale);
        let ihl = ((*buf_ip).ver_ihl & 0x0f) as u16;

        if ihl < 5 || taille < ihl * 4 {
            return 0;
        }

        let csav = (*buf_ip).checksum;
        (*buf_ip).checksum = 0;
        let csap = inet_cksum(buf, (ihl as usize) * 4);
        if csap != csav {
            return 0;
        }

        if is_attached(hdev, ip_dest as c_int) == 1 {
            let dev = get_device(hdev, ip_dest as c_int);
            let hdr_bytes = (ihl as usize) * 4;
            let payload = buf.add(hdr_bytes);
            let payload_len = (taille as c_int) - (hdr_bytes as c_int);
            match (*buf_ip).protocole as c_int {
                ICMP_PROTOCOL => {
                    new_icmp(payload, payload_len, dev, (*buf_ip).ip_source as c_int);
                }
                TCP_PROTOCOL => {
                    new_tcp(payload, payload_len, dev, (*buf_ip).ip_source);
                }
                UDP_PROTOCOL => {
                    new_udp(payload, payload_len, dev, (*buf_ip).ip_source);
                }
                _ => {}
            }
        } else {
            routage_ip(buf, hdev);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn send_over_ip(
    dev: *mut IpDev,
    taille: c_int,
    buf: *mut u8,
    protocole: c_int,
    ip: c_uint,
) -> c_int {
    unsafe {
        if dev.is_null() || (*dev).eth.is_null() || taille <= 0 {
            return -1;
        }
        let dest_mac = ip2mac(ip, (*dev).eth);
        let copy_len = min(1480, taille);

        let mut tmp: PaquetIp = zeroed();
        tmp.ver_ihl = (4 << 4) | 5;
        tmp.typ = 0;
        tmp.lg_totale = res_to_intel((copy_len + (size_of::<PaquetIp>() as c_int)) as u16);
        tmp.id = 0;
        tmp.frag = 0x0040;
        tmp.ttl = 200;
        tmp.protocole = protocole as u8;
        tmp.checksum = 0;
        tmp.ip_source = (*dev).ip;
        tmp.ip_dest = ip;
        tmp.checksum = inet_cksum((&raw const tmp) as *const u8, 5 * 4);

        memcpy(
            BUFFER_IP as *mut c_void,
            (&raw const tmp) as *const c_void,
            size_of::<PaquetIp>(),
        );
        memcpy(
            BUFFER_IP.add(size_of::<PaquetIp>()) as *mut c_void,
            buf as *const c_void,
            copy_len as usize,
        );
        send_paquet(
            (*dev).eth,
            BUFFER_IP,
            copy_len + (size_of::<PaquetIp>() as c_int),
            dest_mac,
            0x0800,
        );
        copy_len
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_to_ip(
    dev: *mut IpDev,
    taille: c_int,
    buf: *mut u8,
    protocole: c_int,
    ip: c_uint,
) -> c_int {
    unsafe {
        let demande = kalloc(size_of::<DemandeIp>() as c_int) as *mut DemandeIp;
        (*demande).dev = dev;
        (*demande).taille = taille;
        (*demande).buf = kalloc(taille) as *mut u8;
        memcpy(
            (*demande).buf as *mut c_void,
            buf as *const c_void,
            taille as usize,
        );
        (*demande).protocole = protocole;
        (*demande).ip = ip;
        enfiler(demande as *mut c_void, FILE_IP);
        wake(PID_GESTION_IP);
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn get_ip_int(ip0: c_int, ip1: c_int, ip2: c_int, ip3: c_int) -> c_uint {
    let bytes = [
        (ip0 & 0xff) as u8,
        (ip1 & 0xff) as u8,
        (ip2 & 0xff) as u8,
        (ip3 & 0xff) as u8,
    ];
    u32::from_le_bytes(bytes)
}

#[unsafe(no_mangle)]
pub extern "C" fn get_ip_str(_ip: *mut c_char) -> c_uint {
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_ip_buffer(nb: c_int) -> c_int {
    unsafe {
        IP_BUFFER_PTRS = kalloc((nb as usize * size_of::<*mut u8>()) as c_int) as *mut *mut u8;
        NB_IP_BUFFER = nb;
        STATE_IP_BUFFER = kalloc(nb) as *mut c_char;
        IP_RECV = kalloc((nb as usize * size_of::<IpRecv>()) as c_int) as *mut IpRecv;

        let mut i = 0;
        while i < nb {
            *IP_BUFFER_PTRS.add(i as usize) = kalloc(0x10000) as *mut u8;
            *STATE_IP_BUFFER.add(i as usize) = IP_FREE;
            i += 1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_ip_buffer(str_out: *mut *mut IpRecv) -> *mut u8 {
    unsafe {
        let flags = irq_disable();
        let mut i = 0;
        while i < NB_IP_BUFFER {
            if *STATE_IP_BUFFER.add(i as usize) == IP_FREE {
                *STATE_IP_BUFFER.add(i as usize) = IP_USED;
                *str_out = IP_RECV.add(i as usize);
                let res = *IP_BUFFER_PTRS.add(i as usize);
                irq_restore(flags);
                return res;
            }
            i += 1;
        }
        irq_restore(flags);
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn free_ip_buffer(buff: *mut u8) -> c_int {
    unsafe {
        let flags = irq_disable();
        let mut i = 0;
        while i < NB_IP_BUFFER {
            if *IP_BUFFER_PTRS.add(i as usize) == buff {
                *STATE_IP_BUFFER.add(i as usize) = IP_FREE;
                irq_restore(flags);
                return 0;
            }
            i += 1;
        }
        irq_restore(flags);
    }
    -1
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn gestion_ip_recv() {
    unsafe {
        loop {
            let recv = file_read(FILE_IP_RECV) as *mut IpRecv;
            ip_new((*recv).hdev, (*recv).buf);
            free_ip_buffer((*recv).buf);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip_new_safe(hdev: *mut EthDev, buf: *mut u8, len: c_int) -> c_int {
    if len <= 0 {
        return 0;
    }
    let copy_len = min(len, 0x10000) as usize;
    let mut recv: *mut IpRecv = ptr::null_mut();

    unsafe {
        let buff = get_ip_buffer(&mut recv);
        if buff.is_null() {
            return 0;
        }
        (*recv).hdev = hdev;
        memcpy(buff as *mut c_void, buf as *const c_void, copy_len);
        (*recv).buf = buff;
        file_write(FILE_IP_RECV, recv as *mut c_void);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn open_ip(param: c_int, _p: *mut Process, typ: c_int) -> c_int {
    unsafe { socket_create(typ, param as u16) }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn do_add_ip(
    namedev: *mut c_char,
    nameip: *mut c_char,
    id: c_int,
    ip: c_uint,
) -> c_int {
    unsafe {
        let eth = get_eth_by_name(namedev, id);
        if eth.is_null() {
            printk(c"ip.c : device %s not found\n".as_ptr(), namedev);
            return -1;
        }
        let ipd = ip_create(ip, nameip);
        add_dev_to_ip(eth, ipd)
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn gestion_ip() {
    unsafe {
        loop {
            let flags = irq_disable();
            while file_vide(FILE_IP) != 0 {
                go_to_sleep(0);
            }
            let demande = dernier(FILE_IP) as *mut DemandeIp;
            defiler(FILE_IP);
            irq_restore(flags);

            send_over_ip(
                (*demande).dev,
                (*demande).taille,
                (*demande).buf,
                (*demande).protocole,
                (*demande).ip,
            );
            kfree((*demande).buf as *mut c_void);
            kfree(demande as *mut c_void);
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_ip() -> c_int {
    unsafe {
        BUFFER_IP = kalloc(0x2000) as *mut u8;
        FILE_IP = creer_file(ONE_READ, 0);
        FILE_IP_RECV = creer_file(ONE_READ, 0);
        init_ip_buffer(50);

        if BUFFER_IP.is_null() {
            return -1;
        }

        PID_GESTION_IP = kernel_thread(gestion_ip);
        PID_GESTION_IP_RECV = kernel_thread(gestion_ip_recv);

        if init_tcp() < 0 {
            kill_tcp();
            kfree(BUFFER_IP as *mut c_void);
            return -1;
        }
        if init_udp() < 0 {
            kill_udp();
            kill_tcp();
            kfree(BUFFER_IP as *mut c_void);
            return -1;
        }
        if init_icmp() < 0 {
            kill_icmp();
            kill_udp();
            kill_tcp();
            kfree(BUFFER_IP as *mut c_void);
            return -1;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn kill_ip() -> c_int {
    unsafe {
        kfree(BUFFER_IP as *mut c_void);
        kill_icmp();
        kill_udp();
        kill_tcp();
    }
    0
}
