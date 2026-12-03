use core::ffi::{c_int, c_uint, c_void};
use core::mem::{size_of, zeroed};
use core::ptr;

use crate::arch::x86_32::{irq_disable, irq_restore};
use crate::drivers::net::ip::ip_str_to_int;
use crate::drivers::net::netcore::send_paquet;
use crate::ffi::{c_ulong, AdresseMac, EthDev, FileStruct, HZ, ONE_READ};
use crate::klib::file::{creer_file, defiler, dernier, enfiler, file_vide};
use crate::klib::mem::{memcpy, memset};
use crate::mm::kalloc::{kalloc, kfree};
use crate::process::{go_to_sleep, kernel_thread, wake};
use crate::scheduler::{current, jiffies};

const ARP_PROTOCOL: u16 = 0x0806;
const MAT_ETHERNET: u16 = 0x0100;
const TYPE_IP: u16 = 0x0008;
const LONG_MAC: u8 = 6;
const LONG_IP: u8 = 4;
const REQUETE: u16 = 0x0100;
const REPONSE: u16 = 0x0200;

const IP2ARP: c_int = 1;
const ARP2IP: c_int = 2;

#[repr(C, packed)]
#[derive(Copy, Clone)]
struct PaquetArp {
    materiel: u16,
    typ: u16,
    long_mac: u8,
    long_protocol: u8,
    req_rep: u16,
    mac_src: AdresseMac,
    ip_src: [u8; 4],
    mac_dest: AdresseMac,
    ip_dest: [u8; 4],
}

#[repr(C)]
struct DemandeArp {
    demande: c_int,
    ip: c_uint,
    ip2: c_uint,
    pid: c_int,
    dev: *mut EthDev,
    mac: AdresseMac,
}

#[repr(C)]
pub struct DemandeArpLogique {
    pid: c_int,
    ip: c_uint,
    next: *mut DemandeArpLogique,
}

#[repr(C)]
struct ArpEntry {
    ip: c_uint,
    time: c_ulong,
    timeout: c_uint,
    last_pid: c_int,
    mac: AdresseMac,
}

static BROADCAST: AdresseMac = AdresseMac {
    a0: 0xff,
    a1: 0xff,
    a2: 0xff,
    a3: 0xff,
    a4: 0xff,
    a5: 0xff,
};

static mut PID_GESTION_ARP: c_int = 0;
static mut FILE_ARP: *mut FileStruct = ptr::null_mut();
static mut TABLE_ARP: *mut ArpEntry = ptr::null_mut();
static mut TAILLE_TABLE: c_int = 0;
static mut LISTE_ATTENTE: *mut DemandeArpLogique = ptr::null_mut();

unsafe fn get_oldest() -> *mut ArpEntry {
    unsafe {
        let mut old: c_ulong = 0xffff_ffff;
        let mut ptr_old = TABLE_ARP;
        let now = ptr::read_volatile(&raw const jiffies);
        let mut i = 0;
        while i < TAILLE_TABLE {
            let entry = TABLE_ARP.add(i as usize);
            if (*entry).time > now {
                (*entry).time = 0;
            }
            if (*entry).time < old {
                old = (*entry).time;
                ptr_old = entry;
            }
            i += 1;
        }
        ptr_old
    }
}

unsafe fn get_by_ip(ip: c_uint) -> *mut ArpEntry {
    unsafe {
        let mut i = 0;
        while i < TAILLE_TABLE {
            let entry = TABLE_ARP.add(i as usize);
            if (*entry).ip == ip {
                return entry;
            }
            i += 1;
        }
    }
    ptr::null_mut()
}

unsafe fn put_in_table(ip: c_uint, mac: AdresseMac, timeout: c_uint) -> c_int {
    unsafe {
        let now = ptr::read_volatile(&raw const jiffies);
        let mut ptr_entry = get_by_ip(ip);
        if !ptr_entry.is_null() {
            (*ptr_entry).mac = mac;
            (*ptr_entry).time = now;
            (*ptr_entry).timeout = timeout;
        } else {
            ptr_entry = get_oldest();
            (*ptr_entry).mac = mac;
            (*ptr_entry).time = now;
            (*ptr_entry).timeout = timeout;
            (*ptr_entry).ip = ip;
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn ip2mac(ip: c_uint, dev: *mut EthDev) -> AdresseMac {
    unsafe {
        if dev.is_null() || (*dev).ip.is_null() {
            return BROADCAST;
        }

        let dem = kalloc(size_of::<DemandeArpLogique>() as c_int) as *mut DemandeArpLogique;
        if dem.is_null() {
            return BROADCAST;
        }

        (*dem).pid = (*current).pid;
        (*dem).ip = ip;
        (*dem).next = ptr::null_mut();
        add_to_liste(dem);

        let mut flags = irq_disable();
        let mut arp = get_by_ip(ip);
        while arp.is_null() {
            irq_restore(flags);
            who_has(ip, dev);
            flags = irq_disable();
            arp = get_by_ip(ip);
            if arp.is_null() {
                irq_restore(flags);
                go_to_sleep(1000);
                flags = irq_disable();
                arp = get_by_ip(ip);
            }
        }
        let res = (*arp).mac;
        irq_restore(flags);

        remove_from_liste(dem);
        kfree(dem as *mut c_void);
        res
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn is_arp(buf: *mut u8) -> c_int {
    unsafe { ((*buf.add(16) == 0x08) && (*buf.add(17) == 0x06)) as c_int }
}

#[unsafe(no_mangle)]
pub extern "C" fn taille_arp(_buf: *mut u8) -> c_int {
    size_of::<PaquetArp>() as c_int
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn arp_new(dev: *mut EthDev, buf: *mut u8) -> c_int {
    unsafe {
        if FILE_ARP.is_null() {
            return 0;
        }

        let pkt = buf as *const PaquetArp;
        let req_rep = ptr::read_unaligned(&raw const (*pkt).req_rep);
        let mac_src = ptr::read_unaligned(&raw const (*pkt).mac_src);
        let mut ip_src = ptr::read_unaligned(&raw const (*pkt).ip_src);
        let mut ip_dest = ptr::read_unaligned(&raw const (*pkt).ip_dest);

        if req_rep == REQUETE {
            let ptr2 = kalloc(size_of::<DemandeArp>() as c_int) as *mut DemandeArp;
            if ptr2.is_null() {
                return 0;
            }
            (*ptr2).demande = ARP2IP;
            (*ptr2).ip = ip_str_to_int(ip_dest.as_mut_ptr());
            (*ptr2).mac = mac_src;
            (*ptr2).dev = dev;
            (*ptr2).ip2 = ip_str_to_int(ip_src.as_mut_ptr());
            if enfiler(ptr2 as *mut c_void, FILE_ARP) != 0 {
                kfree(ptr2 as *mut c_void);
            } else {
                wake(PID_GESTION_ARP);
            }
        }

        if req_rep == REPONSE {
            let ptr2 = kalloc(size_of::<DemandeArp>() as c_int) as *mut DemandeArp;
            if ptr2.is_null() {
                return 0;
            }
            (*ptr2).demande = IP2ARP;
            (*ptr2).ip = ip_str_to_int(ip_src.as_mut_ptr());
            (*ptr2).mac = mac_src;
            (*ptr2).dev = dev;
            if enfiler(ptr2 as *mut c_void, FILE_ARP) != 0 {
                kfree(ptr2 as *mut c_void);
            } else {
                wake(PID_GESTION_ARP);
            }
        }
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn gestion_arp() {
    unsafe {
        loop {
            let flags = irq_disable();
            while file_vide(FILE_ARP) != 0 {
                go_to_sleep(0);
            }
            let demande = dernier(FILE_ARP) as *mut DemandeArp;
            defiler(FILE_ARP);
            irq_restore(flags);

            if (*demande).demande == ARP2IP {
                let dev = (*demande).dev;
                if !dev.is_null() && !(*dev).ip.is_null() && (*demande).ip == (*(*dev).ip).ip {
                    let f2 = irq_disable();
                    let now = ptr::read_volatile(&raw const jiffies);
                    put_in_table((*demande).ip2, (*demande).mac, now + HZ * 60 * 2);
                    irq_restore(f2);

                    let mut arp: PaquetArp = zeroed();
                    arp.materiel = MAT_ETHERNET;
                    arp.typ = TYPE_IP;
                    arp.long_mac = LONG_MAC;
                    arp.long_protocol = LONG_IP;
                    arp.req_rep = REPONSE;
                    arp.mac_src = (*dev).mac;
                    let src_ip = (*(*dev).ip).ip;
                    memcpy(
                        (&raw mut arp.ip_src) as *mut c_void,
                        (&raw const src_ip) as *const c_void,
                        4,
                    );
                    arp.mac_dest = (*demande).mac;
                    let dst_ip = (*demande).ip2;
                    memcpy(
                        (&raw mut arp.ip_dest) as *mut c_void,
                        (&raw const dst_ip) as *const c_void,
                        4,
                    );

                    send_paquet(
                        dev,
                        (&raw mut arp) as *mut u8,
                        size_of::<PaquetArp>() as c_int,
                        (*demande).mac,
                        ARP_PROTOCOL,
                    );
                }
            }

            if (*demande).demande == IP2ARP {
                let f2 = irq_disable();
                let now = ptr::read_volatile(&raw const jiffies);
                put_in_table((*demande).ip, (*demande).mac, now + HZ * 60 * 2);
                irq_restore(f2);
                wake_from_ip((*demande).ip);
            }

            kfree(demande as *mut c_void);
        }
    }
}

unsafe fn who_has(ip: c_uint, dev: *mut EthDev) -> c_int {
    unsafe {
        if dev.is_null() || (*dev).ip.is_null() {
            return -1;
        }
        let mut arp: PaquetArp = zeroed();
        arp.materiel = MAT_ETHERNET;
        arp.typ = TYPE_IP;
        arp.long_mac = LONG_MAC;
        arp.long_protocol = LONG_IP;
        arp.req_rep = REQUETE;
        arp.mac_src = (*dev).mac;
        let dev_ip = (*(*dev).ip).ip;
        memcpy(
            (&raw mut arp.ip_src) as *mut c_void,
            (&raw const dev_ip) as *const c_void,
            4,
        );
        memcpy(
            (&raw mut arp.ip_dest) as *mut c_void,
            (&raw const ip) as *const c_void,
            4,
        );
        send_paquet(
            dev,
            (&raw mut arp) as *mut u8,
            size_of::<PaquetArp>() as c_int,
            BROADCAST,
            ARP_PROTOCOL,
        );
    }
    0
}

unsafe fn add_to_liste(dem: *mut DemandeArpLogique) -> c_int {
    unsafe {
        let flags = irq_disable();
        if LISTE_ATTENTE.is_null() {
            LISTE_ATTENTE = dem;
            (*dem).next = ptr::null_mut();
        } else {
            let mut liste = LISTE_ATTENTE;
            while !(*liste).next.is_null() {
                liste = (*liste).next;
            }
            (*liste).next = dem;
            (*dem).next = ptr::null_mut();
        }
        irq_restore(flags);
    }
    0
}

unsafe fn remove_from_liste(dem: *mut DemandeArpLogique) -> c_int {
    unsafe {
        let flags = irq_disable();
        let mut liste = LISTE_ATTENTE;
        let ret = if liste.is_null() {
            1
        } else if liste == dem {
            LISTE_ATTENTE = (*liste).next;
            0
        } else {
            while !(*liste).next.is_null() && (*liste).next != dem {
                liste = (*liste).next;
            }
            if !(*liste).next.is_null() {
                (*liste).next = (*(*liste).next).next;
                0
            } else {
                1
            }
        };
        irq_restore(flags);
        ret
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn get_from_pid(pid: c_int) -> *mut DemandeArpLogique {
    unsafe {
        let mut liste = LISTE_ATTENTE;
        if liste.is_null() {
            return ptr::null_mut();
        }
        while !(*liste).next.is_null() && (*liste).pid != pid {
            liste = (*liste).next;
        }
        if (*liste).pid == pid {
            return liste;
        }
    }
    ptr::null_mut()
}

unsafe fn wake_from_ip(ip: c_uint) -> c_int {
    unsafe {
        let flags = irq_disable();
        let mut liste = LISTE_ATTENTE;
        while !liste.is_null() {
            if (*liste).ip == ip {
                wake((*liste).pid);
            }
            liste = (*liste).next;
        }
        irq_restore(flags);
    }
    0
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_arp() -> c_int {
    unsafe {
        TABLE_ARP = kalloc((100 * size_of::<ArpEntry>()) as c_int) as *mut ArpEntry;
        if TABLE_ARP.is_null() {
            return -1;
        }
        TAILLE_TABLE = 100;
        memset(TABLE_ARP as *mut c_void, 0, 100 * size_of::<ArpEntry>());

        LISTE_ATTENTE = ptr::null_mut();
        FILE_ARP = creer_file(ONE_READ, 0);
        if FILE_ARP.is_null() {
            kfree(TABLE_ARP as *mut c_void);
            return -1;
        }

        PID_GESTION_ARP = kernel_thread(gestion_arp);
    }
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn kill_arp() -> c_int {
    0
}
