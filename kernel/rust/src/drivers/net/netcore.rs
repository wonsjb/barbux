use core::cmp::min;
use core::ffi::{c_char, c_int, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::drivers::console::printk;
use crate::drivers::net::arp::{arp_new, kill_arp, taille_arp};
use crate::drivers::net::ip::{init_ip, ip_new_safe, kill_ip, taille_ip};
use crate::drivers::net::lo::init_lo;
use crate::drivers::net::ne2k::init_ne2k;
use crate::ffi::{AdresseMac, EthDev, NetworkDriver, PaquetEthernet};
use crate::klib::mem::{memcpy, memset};
use crate::list::{c_strcpy, c_strncmp};
use crate::mm::kalloc::kalloc;

#[repr(C)]
struct ModulesEth {
    eth: *mut EthDev,
    name: [c_char; 50],
    id: c_int,
}

static mut MODULES: *mut ModulesEth = ptr::null_mut();
static mut PAQUET_TMP: *mut u8 = ptr::null_mut();
static mut PAQUET_ENTRANT: *mut u8 = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut device_ne2k: EthDev = EthDev {
    iobase: 0,
    irq: 0,
    mac: AdresseMac {
        a0: 0,
        a1: 0,
        a2: 0,
        a3: 0,
        a4: 0,
        a5: 0,
    },
    ip: ptr::null_mut(),
    write: None,
    start_page: 0,
};

#[unsafe(no_mangle)]
pub extern "C" fn res_to_intel(taille: u16) -> u16 {
    taille.swap_bytes()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn decode_paquet(dev: *mut EthDev, buf: *mut u8, taille: c_int) {
    let mut nb = taille;
    let mut ptr_off: usize = 0;

    unsafe {
        while nb > 255 {
            let pack = buf.add(ptr_off + 4) as *const PaquetEthernet;
            let proto = ptr::read_unaligned(&raw const (*pack).protocol);
            if proto == 0x0608 {
                let i = (taille_arp(buf.add(ptr_off)) & 0xff00) + 0x100;
                if i <= 0 || i > nb {
                    break;
                }
                arp_new(dev, buf.add(ptr_off + 18));
                nb -= i;
                ptr_off += i as usize;
                continue;
            }
            if proto == 0x0008 {
                let i = (taille_ip(buf.add(ptr_off)) & 0xff00) + 0x100;
                if i <= 0 || i > nb {
                    break;
                }
                ip_new_safe(dev, buf.add(ptr_off + 18), nb - 18);
                nb -= i;
                ptr_off += i as usize;
                continue;
            }
            let raw_len =
                u16::from_le_bytes([*buf.add(ptr_off + 2), *buf.add(ptr_off + 3)]) as c_int;
            if raw_len < 18 {
                break;
            }
            let step = ((raw_len + 255) & !255).max(256);
            if step > nb {
                break;
            }
            nb -= step;
            ptr_off += step as usize;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn send_paquet(
    dev: *mut EthDev,
    buf: *mut u8,
    taille: c_int,
    mac: AdresseMac,
    protocol: u16,
) -> c_int {
    let to_send = min(taille, 1500);
    unsafe {
        let mut tmp: PaquetEthernet = zeroed();
        tmp.dest = mac;
        tmp.src = (*dev).mac;
        tmp.protocol = res_to_intel(protocol) as i16;
        memcpy(
            PAQUET_TMP as *mut c_void,
            (&raw const tmp) as *const c_void,
            size_of::<PaquetEthernet>(),
        );
        memcpy(
            PAQUET_TMP.add(size_of::<PaquetEthernet>()) as *mut c_void,
            buf as *const c_void,
            to_send as usize,
        );
        let frame_len = to_send + (size_of::<PaquetEthernet>() as c_int);
        let wire_len = if frame_len < 60 {
            memset(
                PAQUET_TMP.add(frame_len as usize) as *mut c_void,
                0,
                (60 - frame_len) as usize,
            );
            60
        } else {
            frame_len
        };
        if let Some(write_fn) = (*dev).write {
            write_fn(dev, wire_len, PAQUET_TMP);
        }
    }
    to_send
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_net_buffer() -> *mut u8 {
    unsafe { PAQUET_ENTRANT }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_net() -> c_int {
    unsafe {
        printk(c"Initialisation du reseau...\n".as_ptr());

        PAQUET_TMP = kalloc(1600) as *mut u8;
        PAQUET_ENTRANT = kalloc(0x10000) as *mut u8;
        MODULES = kalloc((20 * size_of::<ModulesEth>()) as c_int) as *mut ModulesEth;

        let mut i = 0;
        while i < 20 {
            (*MODULES.add(i)).eth = ptr::null_mut();
            i += 1;
        }

        if init_ip() < 0 {
            printk(c"La pile ip ne peut etre initialisee\n".as_ptr());
            kill_ip();
            return -1;
        }

        if crate::drivers::net::arp::init_arp() < 0 {
            printk(c"La pile arp ne peut etre initialisee\n".as_ptr());
            kill_arp();
            kill_ip();
            return -1;
        }

        device_ne2k.iobase = 0x220;
        device_ne2k.irq = 5;
        init_ne2k(&raw mut device_ne2k);
        add_eth(
            c"ne2k".as_ptr() as *mut c_char,
            0,
            &raw mut device_ne2k,
        );

        let tmp = kalloc(size_of::<EthDev>() as c_int) as *mut EthDev;
        if !tmp.is_null() {
            (*tmp).ip = ptr::null_mut();
            (*tmp).write = None;
            init_lo(tmp);
            add_eth(c"lo".as_ptr() as *mut c_char, 0, tmp);
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_eth_by_name(name: *mut c_char, id: c_int) -> *mut EthDev {
    unsafe {
        if MODULES.is_null() {
            return ptr::null_mut();
        }
        let mut i = 0;
        while i < 20 {
            let m = MODULES.add(i);
            if !(*m).eth.is_null() && c_strncmp(name, (*m).name.as_ptr(), 50) == 0 && id == (*m).id
            {
                return (*m).eth;
            }
            i += 1;
        }
    }
    ptr::null_mut()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn add_eth(name: *mut c_char, id: c_int, eth: *mut EthDev) -> c_int {
    unsafe {
        if MODULES.is_null() {
            return -1;
        }
        let mut i = 0;
        while i < 20 {
            let m = MODULES.add(i);
            if (*m).eth.is_null() {
                (*m).eth = eth;
                c_strcpy((*m).name.as_mut_ptr(), name);
                (*m).id = id;
                return 0;
            }
            i += 1;
        }
    }
    -1
}

unsafe extern "C" fn netcore_driver_init(_driver: *mut NetworkDriver) -> c_int {
    unsafe { init_net() }
}

#[used]
#[unsafe(no_mangle)]
#[unsafe(link_section = ".driver.net")]
pub static mut netcore_driver: NetworkDriver = NetworkDriver {
    name: c"ne2k".as_ptr(),
    init: Some(netcore_driver_init),
    close: None,
    get_device: None,
    next: ptr::null_mut(),
};
