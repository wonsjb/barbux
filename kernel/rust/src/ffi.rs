use core::ffi::{c_char, c_int, c_uint, c_void, VaList};
use core::mem::{offset_of, size_of};

use crate::list::ListHead;

pub type c_long = i32;
pub type c_ulong = u32;

pub const KERNEL_CS: u32 = 0x10;
pub const KERNEL_DS: u32 = 0x18;
pub const USER_CS: u32 = 0x23;
pub const USER_DS: u32 = 0x2b;

pub const DEFAULT_EFLAGS: u32 = 0x2 | 0x4 | 0x80 | 0x200;
pub const MULTIBOOT_BOOTLOADER_MAGIC: u32 = 0x2BADB002;
pub const MAX_E820_ENTRIES: usize = 32;
pub const MAX_CPUS: usize = 1;

pub const HZ: c_ulong = 100;
pub const PAGE_SIZE: usize = 4096;
pub const PAGE_SIZE_LOG: u32 = 12;
pub const PAGE_MASK: u32 = 0xffff_f000;
pub const KSTACK_SZ: u32 = 0x4000;

pub const PG_DIR_ENTRIES: usize = PAGE_SIZE / 4;
pub const PG_TABLE_ENTRIES: usize = PAGE_SIZE / 4;
pub const PG_MAP_CACHE_DIR: usize = 1000;
pub const PG_MAP_CACHE_ADDR: u32 = (PG_MAP_CACHE_DIR as u32) << 22;

pub const PG_DIR_PRESENT: u32 = 1;
pub const PG_DIR_RW: u32 = 1 << 1;
pub const PG_DIR_US: u32 = 1 << 2;
pub const PG_DIR_ADDR: u32 = 0xffff_f000;

pub const PG_TABLE_PRESENT: u32 = 1;
pub const PG_TABLE_RW: u32 = 1 << 1;
pub const PG_TABLE_US: u32 = 1 << 2;
pub const PG_TABLE_ALLOC: u32 = 1 << 9;
pub const PG_TABLE_CACHE: u32 = 1 << 10;
pub const PG_TABLE_ADDR: u32 = 0xffff_f000;

pub const E820_RAM: u32 = 1;
pub const E820_RESERVED: u32 = 2;
pub const E820_ACPI: u32 = 3;
pub const E820_NVS: u32 = 4;

pub const FREE_BY_UNLOCK: c_int = 1;
pub const FREE_BY_LOCK: c_int = 2;

pub const ALL_READ: c_int = 0x0000_0001;
pub const ONE_READ: c_int = 0x0000_0002;
pub const WRITE_NO_BLOC: c_int = 0x0000_0004;
pub const READ_NO_BLOC: c_int = 0x0000_0008;
pub const STATIC_FILE: c_int = 0x0000_0010;

pub const HEAP_VIRT_ADDR: u32 = 0xD000_0000;
pub const MAX_HEAP_SIZE: u32 = 16 << 20;

pub const RUNNING: c_int = 0;
pub const STOPPED: c_int = 1;
pub const SLEEPING: c_int = 2;
pub const UNINTERRUPTIBLE: c_int = 3;
pub const MORT: c_int = 4;

pub const LOCKED: c_int = 0;
pub const UNLOCKED: c_int = 1;
pub const O_RDONLY: c_int = 1;
pub const O_WRONLY: c_int = 2;
pub const O_RDWR: c_int = O_RDONLY | O_WRONLY;
pub const NB_FICHIER: usize = 10;
pub const BLOCK_FLAG: c_int = 0x0000_0001;

pub const ENOMEM: c_int = 10;
pub const ENOENT: c_int = 11;
pub const EINVAL: c_int = 12;
pub const ENXIO: c_int = 13;
pub const EBUSY: c_int = 14;
pub const EIO: c_int = 15;
pub const ENOPERM: c_int = 20;
pub const ENOFILE: c_int = 21;

pub const ERR_NONE: c_int = 0;
pub const ERR_BAD_FILE_TYPE: c_int = 50;
pub const ERR_BAD_FS: c_int = 51;
pub const ERR_FILE_NOT_FOUND: c_int = 52;

pub const IOCTL_ECHO: c_int = 10;
pub const IOCTL_NOECHO: c_int = 11;
pub const IOCTL_BLOCK: c_int = 12;
pub const IOCTL_NOBLOCK: c_int = 13;
pub const IOCTL_SCROLL: c_int = 14;
pub const IOCTL_NOSCROLL: c_int = 15;
pub const CONSOLE_BUFFER_SIZE: usize = 10;

pub const UDP_PROTOCOL: c_int = 17;
pub const TCP_PROTOCOL: c_int = 6;
pub const ICMP_PROTOCOL: c_int = 1;
pub const SOCK_UDP: c_int = 10;
pub const SOCK_TCP_CLIENT: c_int = 11;
pub const SOCK_TCP_SERVEUR: c_int = 12;
pub const IOCTL_TCP_ACCEPT: c_int = 20;
pub const IOCTL_TCP_CONNECT: c_int = 21;

pub const BMODULE_MAGIC: u32 = 0x444f4d42;
pub const BM_SYMTABLE_MAGIC: u32 = 0x534d5953;

pub const BARBUX_MAJOR_VERSION: c_int = 1;
pub const BARBUX_MINOR_VERSION: c_int = 0;
pub const BARBUX_PATCH_VERSION: c_int = 42;

pub const CPU_VENDOR_UNKNOWN: c_uint = 0;
pub const CPU_VENDOR_INTEL: c_uint = 1;
pub const CPU_VENDOR_AMD: c_uint = 2;

pub const INTEL_FEAT_MASK: u32 = 0xbfeffbff;
pub const AMD_FEAT_MASK: u32 = 0x078ffbff;
pub const INTEL_FEAT2_MASK: u32 = 0x00004599;
pub const AMD_FEAT2_MASK: u32 = 0xe0500000;
pub const CPUID_FEAT_HTT: u32 = 28;

pub const CORE_NOT_INIT: c_uint = 0;
pub const CORE_SUCCES: c_uint = 1;
pub const CORE_FAILED: c_uint = 2;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Stat {
    pub st_dev: c_int,
    pub st_ino: c_int,
    pub st_mode: c_int,
    pub st_nlink: c_int,
    pub st_uid: c_int,
    pub st_gid: c_int,
    pub st_rdev: c_int,
    pub st_size: c_long,
    pub st_blksize: c_int,
    pub st_blocks: c_int,
    pub st_atime: c_int,
    pub st_mtime: c_int,
    pub st_ctime: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Semaphore {
    pub mutex: c_int,
    pub sid: c_int,
}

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

#[repr(C)]
#[derive(Copy, Clone)]
pub struct IdtEntry {
    pub a: u32,
    pub b: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct TrapFrame {
    pub ebx: u32,
    pub ecx: u32,
    pub edx: u32,
    pub esi: u32,
    pub edi: u32,
    pub ebp: u32,
    pub ds: u32,
    pub es: u32,
    pub fs: u32,
    pub gs: u32,
    pub eax: u32,
    pub code: u32,
    pub eip: u32,
    pub cs: u32,
    pub eflags: u32,
    pub esp: u32,
    pub ss: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct EarlyTrapFrame {
    pub ebx: u32,
    pub ecx: u32,
    pub edx: u32,
    pub esi: u32,
    pub edi: u32,
    pub ebp: u32,
    pub ds: u32,
    pub es: u32,
    pub fs: u32,
    pub gs: u32,
    pub eax: u32,
    pub vector: u32,
    pub code: u32,
    pub eip: u32,
    pub cs: u32,
    pub eflags: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ProcessContext {
    pub esp: c_ulong,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ProcMem {
    pub code: *mut c_void,
    pub constdata: *mut c_void,
    pub env: *mut c_void,
    pub pile: *mut c_void,
    pub data: *mut c_void,
}

#[repr(C)]
pub struct Process {
    pub context: ProcessContext,
    pub stack: u32,
    pub kernel: c_int,
    pub pid: c_int,
    pub uid: c_int,
    pub priority: c_int,
    pub prev: *mut Process,
    pub suiv: *mut Process,
    pub state: c_int,
    pub ttl: c_long,
    pub tts: c_ulong,
    pub utime: c_ulong,
    pub stime: c_ulong,
    pub timeout: c_int,
    pub console: c_int,
    pub meminfo: *mut c_void,
    pub fichier: *mut *mut Fichier,
    pub semaphore: c_int,
    pub vengence: Option<unsafe extern "C" fn()>,
    pub parent: *mut Process,
    pub signal_parent: c_int,
    pub implant: ProcMem,
    pub nb_fils: c_int,
    pub fils_waiting: *mut Process,
    pub wait_fils: c_int,
    pub mutex_wait: *mut MutexStruct,
    pub mutex_wait2: *mut MutexStruct,
    pub mutex_wait3: *mut MutexStruct,
    pub ret_val: c_int,
    pub wait_for_wait: c_int,
    pub value: *mut c_void,
    pub space: *mut Space,
    pub fifo: *mut FileStruct,
    pub _errno: c_int,
    pub error_desc: *mut c_char,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Tss {
    pub ret: c_int,
    pub esp0: c_int,
    pub ss0: i16,
    pub dummy0: i16,
    pub esp1: c_int,
    pub ss1: i16,
    pub dummy1: i16,
    pub esp2: c_int,
    pub ss2: i16,
    pub dummy2: i16,
    pub reserved: c_int,
    pub eip: c_int,
    pub eflags: c_int,
    pub eax: c_int,
    pub ecx: c_int,
    pub edx: c_int,
    pub ebx: c_int,
    pub esp: c_int,
    pub ebp: c_int,
    pub esi: c_int,
    pub edi: c_int,
    pub es: i16,
    pub dummy4: i16,
    pub cs: i16,
    pub dummy5: i16,
    pub ss: i16,
    pub dummy6: i16,
    pub ds: i16,
    pub dummy7: i16,
    pub fs: i16,
    pub dummy8: i16,
    pub gs: i16,
    pub dummy9: i16,
    pub gdt: i16,
    pub dummy10: i16,
    pub t_flag: i16,
    pub carte_es: i16,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct I386CpuData {
    pub idt: u32,
    pub gdt: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct CpuInfo {
    pub x86: u8,
    pub vendor_str: [c_char; 13],
    pub vendor: c_uint,
    pub max_cpuid: u8,
    pub max_ext_cpuid: u8,
    pub typ: u8,
    pub family: u8,
    pub model: u8,
    pub stepping: u8,
    pub features: u32,
    pub features2: u32,
    pub brand_id: u8,
    pub cflush_sz: u8,
    pub ht_count: u8,
    pub apic_id: u8,
    pub tlb_info: [u32; 4],
    pub brand_str: [c_char; 49],
    pub vendor_name: *const c_char,
    pub model_name: *const c_char,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Cpu {
    pub id: c_int,
    pub flags: c_int,
    pub infos: CpuInfo,
    pub data: I386CpuData,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MultibootInfo {
    pub flags: c_ulong,
    pub mem_lower: c_ulong,
    pub mem_upper: c_ulong,
    pub boot_device: c_ulong,
    pub cmdline: c_ulong,
    pub mods_count: c_ulong,
    pub mods_addr: c_ulong,
    pub u: [c_ulong; 4],
    pub mmap_length: c_ulong,
    pub mmap_addr: c_ulong,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MultibootModule {
    pub mod_start: c_ulong,
    pub mod_end: c_ulong,
    pub string: c_ulong,
    pub reserved: c_ulong,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct E820Entry {
    pub start: u64,
    pub size: u64,
    pub typ: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct E820Map {
    pub n_entries: c_int,
    pub entries: [E820Entry; MAX_E820_ENTRIES],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MemInfo {
    pub lowmem: u32,
    pub highmem: u32,
    pub map: E820Map,
    pub phys_pages: u32,
    pub heap_pages: u32,
    pub used_pages: u32,
    pub src: u16,
}

#[repr(C)]
pub struct BlockDev {
    pub devfs_open: Option<unsafe extern "C" fn(*mut Fichier, c_int, *mut BlockDev) -> c_int>,
    pub read: Option<
        unsafe extern "C" fn(*mut BlockDev, *mut Process, *mut c_void, c_int, c_int, c_int) -> c_int,
    >,
    pub write: Option<
        unsafe extern "C" fn(
            *mut BlockDev,
            *mut Process,
            *const c_void,
            c_int,
            c_int,
            c_int,
        ) -> c_int,
    >,
    pub close: Option<unsafe extern "C" fn(*mut BlockDev) -> c_int>,
    pub size: usize,
    pub bloc_size: usize,
    pub bloc_size_bit: c_int,
    pub driver: *mut BlockDriver,
    pub next: *mut BlockDev,
    pub data: *mut c_void,
}

#[repr(C)]
pub struct BlockDriver {
    pub name: *const c_char,
    pub init: Option<unsafe extern "C" fn(*mut BlockDriver) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut BlockDriver) -> c_int>,
    pub get_device: Option<unsafe extern "C" fn(*const c_char, *mut BlockDriver) -> *mut BlockDev>,
    pub next: *mut BlockDriver,
}

unsafe impl Sync for BlockDriver {}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct CharDev {
    pub param: c_int,
    pub open: Option<unsafe extern "C" fn(*mut Fichier, c_int, *mut CharDev) -> c_int>,
}

#[repr(C)]
pub struct CharDriver {
    pub name: *const c_char,
    pub init: Option<unsafe extern "C" fn(*mut CharDriver) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut CharDriver) -> c_int>,
    pub get_device: Option<unsafe extern "C" fn(*const c_char) -> CharDev>,
    pub next: *mut CharDriver,
}

unsafe impl Sync for CharDriver {}

#[repr(C)]
pub struct FsDriver {
    pub name: *const c_char,
    pub init: Option<unsafe extern "C" fn(*mut FsDriver) -> c_int>,
    pub mount: Option<unsafe extern "C" fn(*mut VfsRep, *mut BlockDev, *mut FsDriver) -> c_int>,
    pub next: *mut FsDriver,
}

unsafe impl Sync for FsDriver {}

#[repr(C)]
pub struct VfsRep {
    pub name: *mut c_char,
    pub pere: *mut VfsRep,
    pub fils: *mut VfsRep,
    pub next: *mut VfsRep,
    pub open: Option<unsafe extern "C" fn(*mut Fichier, *const c_char, c_int, *mut VfsRep) -> c_int>,
    pub unlink: Option<unsafe extern "C" fn(*const c_char, *mut VfsRep) -> c_int>,
    pub stat: Option<unsafe extern "C" fn(*mut Stat, *const c_char, *mut VfsRep) -> c_int>,
    pub exec: Option<unsafe extern "C" fn(*const c_char, c_int, c_int, *mut VfsRep) -> c_int>,
    pub umount: Option<unsafe extern "C" fn(*mut VfsRep) -> c_int>,
    pub label: Option<unsafe extern "C" fn(*mut c_char, *mut VfsRep) -> c_int>,
    pub owner: c_int,
    pub data: *mut c_void,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Heure {
    pub heures: c_char,
    pub minutes: c_char,
    pub secondes: c_char,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Date {
    pub jour: c_char,
    pub mois: c_char,
    pub annee: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct VfsFichier {
    pub nom: [c_char; 255],
    pub heuremodif: Heure,
    pub datemodif: Date,
    pub dernieraccess: Date,
    pub heurecreation: Heure,
    pub datecreation: Date,
    pub taille: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Console {
    pub x: c_int,
    pub y: c_int,
    pub video: *mut c_char,
    pub couleur: *mut c_char,
    pub prev: *mut Console,
    pub suiv: *mut Console,
    pub numero: c_int,
    pub buffer_clavier: [c_char; CONSOLE_BUFFER_SIZE],
    pub touche_in_buffer: c_int,
    pub pos_lire: c_int,
    pub pos_ecrire: c_int,
    pub wait: c_int,
    pub current_couleur: c_char,
    pub pending: *mut Process,
    pub owner: c_int,
    pub read_bloc: *mut Process,
    pub bloc: c_int,
    pub echo: c_int,
    pub scroll: c_int,
    pub clavier: *mut FileStruct,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct DrvGeom {
    pub heads: u8,
    pub tracks: u8,
    pub spt: u8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct FloppyDev {
    pub mutex: *mut MutexStruct,
    pub to_wake: *mut Process,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct DmaChannel {
    pub page: u8,
    pub offset: u8,
    pub length: u8,
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
pub struct IdeDeviceInfo {
    pub general_config_info: u16,
    pub nb_logical_cylinders: u16,
    pub reserved1: u16,
    pub nb_logical_heads: u16,
    pub unformatted_bytes_track: u16,
    pub unformatted_bytes_sector: u16,
    pub nb_logical_sectors: u16,
    pub vendor1: [u16; 3],
    pub serial_number: [u8; 20],
    pub buffer_type: u16,
    pub buffer_size: u16,
    pub ecc_bytes: u16,
    pub firmware_revision: [u8; 8],
    pub model_number: [u8; 40],
    pub max_multisect: u8,
    pub vendor2: u8,
    pub dword_io: u16,
    pub vendor3: u8,
    pub capabilities: u8,
    pub reserved2: u16,
    pub vendor4: u8,
    pub pio_trans_mode: u8,
    pub vendor5: u8,
    pub dma_trans_mode: u8,
    pub fields_valid: u16,
    pub cur_logical_cylinders: u16,
    pub cur_logical_heads: u16,
    pub cur_logical_sectors: u16,
    pub capacity1: u16,
    pub capacity0: u16,
    pub multsect: u8,
    pub multsect_valid: u8,
    pub lba_capacity: u32,
    pub dma_1word: u16,
    pub dma_multiword: u16,
    pub pio_modes: u16,
    pub min_mword_dma: u16,
    pub recommended_mword_dma: u16,
    pub min_pio_cycle_time: u16,
    pub min_pio_cycle_time_iordy: u16,
    pub reserved3: [u16; 11],
    pub major_version: u16,
    pub minor_version: u16,
    pub command_sets1: u16,
    pub command_sets2: u16,
    pub reserved4: [u16; 4],
    pub dma_ultra: u16,
    pub reserved5: [u16; 37],
    pub last_lun: u16,
    pub reserved6: u16,
    pub security: u16,
    pub reserved7: [u16; 127],
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
pub struct DskPart {
    pub boot: u8,
    pub tete_debut: u8,
    pub sect_debut: u8,
    pub cyl_debut: u8,
    pub typ: u8,
    pub tete_fin: u8,
    pub sect_fin: u8,
    pub cyl_fin: u8,
    pub sect_sb: c_ulong,
    pub taille: c_ulong,
}

#[repr(C, packed)]
#[derive(Copy, Clone)]
pub struct Secteur0 {
    pub mbr: [u8; 0x1be],
    pub part1: DskPart,
    pub part2: DskPart,
    pub part3: DskPart,
    pub part4: DskPart,
    pub magic: [u8; 2],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct IdeDevice {
    pub id: c_uint,
    pub typ: c_uint,
    pub cylinder_nb: u16,
    pub head_nb: u16,
    pub sector_per_track: u16,
    pub block_count: c_int,
    pub blk_size: c_int,
    pub model_name: [c_char; 41],
    pub part: [DskPart; 4],
    pub ctrl: *mut IdeController,
    pub mutex: *mut MutexStruct,
    pub flags: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct IdeController {
    pub id: c_uint,
    pub ioaddr: u16,
    pub irq: u16,
    pub state: c_uint,
    pub devices: [IdeDevice; 2],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AdresseMac {
    pub a0: u8,
    pub a1: u8,
    pub a2: u8,
    pub a3: u8,
    pub a4: u8,
    pub a5: u8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct NetworkDev {
    pub iobase: c_int,
    pub irq: c_int,
    pub mac: AdresseMac,
}

#[repr(C)]
pub struct EthDev {
    pub iobase: c_int,
    pub irq: c_int,
    pub mac: AdresseMac,
    pub ip: *mut IpDev,
    pub write: Option<unsafe extern "C" fn(*mut EthDev, c_int, *const u8) -> c_int>,
    pub start_page: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct PaquetEthernet {
    pub dest: AdresseMac,
    pub src: AdresseMac,
    pub protocol: i16,
}

#[repr(C)]
pub struct NetworkDriver {
    pub name: *const c_char,
    pub init: Option<unsafe extern "C" fn(*mut NetworkDriver) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut NetworkDriver) -> c_int>,
    pub get_device: Option<unsafe extern "C" fn(*const c_char) -> NetworkDev>,
    pub next: *mut NetworkDriver,
}

unsafe impl Sync for NetworkDriver {}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct IpDev {
    pub ip: c_uint,
    pub masque: c_uint,
    pub broadcast: c_uint,
    pub gw: c_uint,
    pub eth: *mut EthDev,
    pub name: [c_char; 50],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct PaquetIp {
    pub ver_ihl: u8,
    pub typ: u8,
    pub lg_totale: u16,
    pub id: u16,
    pub frag: u16,
    pub ttl: u8,
    pub protocole: u8,
    pub checksum: u16,
    pub ip_source: c_uint,
    pub ip_dest: c_uint,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct EnteteUdp {
    pub port_source: u16,
    pub port_dest: u16,
    pub longueur: u16,
    pub checksum: u16,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct UdpSocket {
    pub request: *mut UdpRequest,
    pub buffer: *mut u8,
    pub file_udp: *mut FileStruct,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct UdpRequest {
    pub port: u16,
    pub dev: *mut IpDev,
    pub sock: *mut UdpSocket,
    pub next: *mut UdpRequest,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct PaquetUdp {
    pub taille: u16,
    pub port: u16,
    pub ip: c_uint,
    pub data: [c_char; 4],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct TcpAddr {
    pub ip: c_uint,
    pub port: u16,
    pub _pad: u16,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct UdpCksum {
    pub ip_source: c_uint,
    pub ip_dest: c_uint,
    pub zero: u8,
    pub proto: u8,
    pub taille: u16,
    pub port_source: u16,
    pub port_dest: u16,
    pub longueur: u16,
    pub checksum: u16,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct BmoduleHeader {
    pub magic: u32,
    pub model: u32,
    pub size: u32,
    pub cksum: u32,
}

#[repr(C)]
pub struct BmoduleHandler {
    pub link: ListHead,
    pub modules: ListHead,
    pub init: Option<unsafe extern "C" fn()>,
    pub match_fn: Option<unsafe extern "C" fn(*mut BmoduleHeader) -> c_int>,
    pub attach: Option<unsafe extern "C" fn(*mut Bmodule) -> c_int>,
    pub detach: Option<unsafe extern "C" fn(*mut Bmodule) -> c_int>,
    pub destroy: Option<unsafe extern "C" fn()>,
}

unsafe impl Sync for BmoduleHandler {}

#[repr(C)]
pub struct Bmodule {
    pub link: ListHead,
    pub header: *mut BmoduleHeader,
    pub handler: *mut BmoduleHandler,
    pub addr: u32,
}

#[repr(C)]
pub struct Symbol {
    pub link: ListHead,
    pub name: *const c_char,
    pub addr: u32,
    pub typ: c_char,
}

#[repr(C)]
pub struct CoreDriver {
    pub name: *const c_char,
    pub deps: *const *const c_char,
    pub usage_nb: c_int,
    pub init: Option<unsafe extern "C" fn(*mut CoreDriver) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut CoreDriver) -> c_int>,
    pub state: c_uint,
    pub next: *mut CoreDriver,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ProcIn {
    pub num_process: c_int,
    pub nb_code_page: c_int,
    pub code_entry: *mut c_void,
    pub nb_data_pages: c_int,
    pub data_entry: *mut c_void,
    pub nb_stack_pages: c_int,
    pub stack_entry: *mut c_void,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ProcOut {
    pub code_entry: *mut c_void,
    pub data_entry: *mut c_void,
    pub stack_entry: *mut c_void,
    pub cr3: c_ulong,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MemProc {
    pub in_cfg: ProcIn,
    pub out: ProcOut,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MemoryMap {
    pub size: c_ulong,
    pub base_addr_low: c_ulong,
    pub base_addr_high: c_ulong,
    pub length_low: c_ulong,
    pub length_high: c_ulong,
    pub typ: c_ulong,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct KallocHeader {
    pub prev: *mut KallocHeader,
    pub next: *mut KallocHeader,
    pub flags: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct HeapDesc {
    pub start: *mut KallocHeader,
    pub end: *mut KallocHeader,
    pub size: u32,
    pub max_free_size: u32,
    pub mutex: *mut MutexStruct,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct FiletMutex {
    pub tete: *mut Process,
    pub corps: *mut FiletMutex,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct FileMutex {
    pub deb: *mut FiletMutex,
    pub fin: *mut FiletMutex,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MutexStruct {
    pub sem: c_int,
    pub state: c_int,
    pub wait: *mut FileMutex,
    pub mode: c_int,
    pub free: *mut c_void,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Filet {
    pub tete: *mut c_void,
    pub corps: *mut Filet,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct FileStruct {
    pub mutex: *mut MutexStruct,
    pub queue: *mut MutexStruct,
    pub deb: *mut Filet,
    pub fin: *mut Filet,
    pub mode: c_int,
    pub waiting: c_int,
    pub size_max: c_int,
    pub size: c_int,
    pub static_tab: *mut *mut c_void,
    pub static_deb: c_int,
    pub static_fin: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct VarTab {
    pub size: c_int,
    pub cellsize: c_int,
    pub occuped: c_int,
    pub increment: c_int,
    pub data: *mut c_void,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct SSection {
    pub base: *mut c_void,
    pub size: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct DSection {
    pub base: *mut c_void,
    pub size: c_int,
    pub next: *mut DSection,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Cr3Stack {
    pub cr3place: c_int,
    pub next: *mut Cr3Stack,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub union SpaceSections {
    pub mem: *mut SSection,
    pub first: *mut DSection,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct Space {
    pub max_section: c_int,
    pub cur_section: c_int,
    pub numprocess: c_int,
    pub cr3place: c_int,
    pub cr3: c_ulong,
    pub phys_cr3: c_ulong,
    pub phys_meminfo: c_ulong,
    pub sections: SpaceSections,
}

#[repr(C)]
pub struct Fichier {
    pub write: Option<unsafe extern "C" fn(*const c_char, c_int, *mut Fichier) -> c_int>,
    pub read: Option<unsafe extern "C" fn(*mut c_char, c_int, *mut Fichier) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut Fichier) -> c_int>,
    pub ioctl: Option<unsafe extern "C" fn(c_int, *mut c_void, *mut Fichier) -> c_int>,
    pub fstat: Option<unsafe extern "C" fn(*mut Stat, *mut Fichier) -> c_int>,
    pub data: *mut c_void,
    pub param: c_int,
    pub block: c_int,
    pub pos: c_int,
    pub state: c_int,
    pub timeout: c_int,
    pub owner: *mut Process,
    pub nb: c_int,
    pub size: c_int,
}

const _: () = {
    assert!(size_of::<*const u8>() == 4);
    assert!(size_of::<c_int>() == 4);
    assert!(size_of::<c_long>() == 4);
    assert!(size_of::<TrapFrame>() == 68);
    assert!(size_of::<EarlyTrapFrame>() == 64);
    assert!(size_of::<Process>() == 156);
    assert!(offset_of!(Process, context) == 0);
    assert!(offset_of!(Process, stack) == 4);
    assert!(offset_of!(Process, kernel) == 8);
    assert!(offset_of!(Process, pid) == 12);
    assert!(offset_of!(Process, priority) == 20);
    assert!(offset_of!(Process, space) == 140);
    assert!(offset_of!(Process, _errno) == 148);
    assert!(size_of::<CpuInfo>() == 116);
    assert!(size_of::<Cpu>() == 132);
    assert!(offset_of!(Cpu, id) == 0);
    assert!(offset_of!(Cpu, infos) == 8);
    assert!(offset_of!(Cpu, data) == 124);
    assert!(size_of::<MultibootInfo>() == 52);
    assert!(offset_of!(MultibootInfo, cmdline) == 16);
    assert!(size_of::<MultibootModule>() == 16);
    assert!(size_of::<E820Entry>() == 20);
    assert!(size_of::<MemInfo>() == 668);
    assert!(offset_of!(MemInfo, heap_pages) == 656);
    assert!(offset_of!(MemInfo, used_pages) == 660);
    assert!(size_of::<BlockDriver>() == 20);
    assert!(offset_of!(BlockDriver, get_device) == 12);
    assert!(size_of::<ListHead>() == 8);
    assert!(size_of::<BmoduleHeader>() == 16);
    assert!(size_of::<Bmodule>() == 20);
    assert!(offset_of!(Bmodule, link) == 0);
    assert!(size_of::<BmoduleHandler>() == 36);
    assert!(offset_of!(BmoduleHandler, link) == 0);
    assert!(size_of::<Symbol>() == 20);
    assert!(offset_of!(Symbol, link) == 0);
    assert!(size_of::<CoreDriver>() == 28);
    assert!(offset_of!(CoreDriver, state) == 20);
    assert!(offset_of!(CoreDriver, next) == 24);
    assert!(size_of::<MemProc>() == 44);
    assert!(offset_of!(MemProc, out) == 28);
    assert!(size_of::<Fichier>() == 56);
    assert!(offset_of!(Fichier, read) == 4);
    assert!(offset_of!(Fichier, close) == 8);
    assert!(offset_of!(Fichier, owner) == 44);
    assert!(offset_of!(Fichier, size) == 52);
    assert!(size_of::<Tss>() == 104);
    assert!(offset_of!(Tss, esp0) == 4);
    assert!(offset_of!(Tss, ss0) == 8);
    assert!(size_of::<MemoryMap>() == 24);
    assert!(offset_of!(MemoryMap, base_addr_low) == 4);
    assert!(offset_of!(MemoryMap, typ) == 20);
    assert!(size_of::<KallocHeader>() == 12);
    assert!(offset_of!(KallocHeader, flags) == 8);
    assert!(size_of::<HeapDesc>() == 20);
    assert!(offset_of!(HeapDesc, mutex) == 16);
    assert!(size_of::<FiletMutex>() == 8);
    assert!(offset_of!(FiletMutex, corps) == 4);
    assert!(size_of::<FileMutex>() == 8);
    assert!(offset_of!(FileMutex, fin) == 4);
    assert!(size_of::<MutexStruct>() == 20);
    assert!(offset_of!(MutexStruct, free) == 16);
    assert!(size_of::<Filet>() == 8);
    assert!(offset_of!(Filet, corps) == 4);
    assert!(size_of::<FileStruct>() == 44);
    assert!(offset_of!(FileStruct, mode) == 16);
    assert!(offset_of!(FileStruct, static_tab) == 32);
    assert!(offset_of!(FileStruct, static_fin) == 40);
    assert!(size_of::<VarTab>() == 20);
    assert!(offset_of!(VarTab, data) == 16);
    assert!(size_of::<Space>() == 32);
    assert!(offset_of!(Space, cr3) == 16);
    assert!(offset_of!(Space, sections) == 28);
    assert!(size_of::<SSection>() == 8);
    assert!(size_of::<DSection>() == 12);
    assert!(size_of::<Cr3Stack>() == 8);
    assert!(size_of::<BlockDev>() == 40);
    assert!(offset_of!(BlockDev, size) == 16);
    assert!(offset_of!(BlockDev, bloc_size_bit) == 24);
    assert!(offset_of!(BlockDev, data) == 36);
    assert!(size_of::<CharDev>() == 8);
    assert!(offset_of!(CharDev, open) == 4);
    assert!(size_of::<CharDriver>() == 20);
    assert!(offset_of!(CharDriver, get_device) == 12);
    assert!(size_of::<FsDriver>() == 16);
    assert!(offset_of!(FsDriver, mount) == 8);
    assert!(offset_of!(FsDriver, next) == 12);
    assert!(size_of::<VfsRep>() == 48);
    assert!(offset_of!(VfsRep, open) == 16);
    assert!(offset_of!(VfsRep, umount) == 32);
    assert!(offset_of!(VfsRep, data) == 44);
    assert!(size_of::<Heure>() == 3);
    assert!(size_of::<Date>() == 8);
    assert!(offset_of!(Date, annee) == 4);
    assert!(size_of::<VfsFichier>() == 292);
    assert!(offset_of!(VfsFichier, heuremodif) == 255);
    assert!(offset_of!(VfsFichier, datemodif) == 260);
    assert!(offset_of!(VfsFichier, taille) == 288);
    assert!(size_of::<Console>() == 88);
    assert!(offset_of!(Console, numero) == 24);
    assert!(offset_of!(Console, buffer_clavier) == 28);
    assert!(offset_of!(Console, touche_in_buffer) == 40);
    assert!(offset_of!(Console, current_couleur) == 56);
    assert!(offset_of!(Console, pending) == 60);
    assert!(offset_of!(Console, clavier) == 84);
    assert!(size_of::<DrvGeom>() == 3);
    assert!(size_of::<FloppyDev>() == 8);
    assert!(size_of::<DmaChannel>() == 3);
    assert!(size_of::<IdeDeviceInfo>() == 512);
    assert!(offset_of!(IdeDeviceInfo, model_number) == 54);
    assert!(offset_of!(IdeDeviceInfo, lba_capacity) == 120);
    assert!(offset_of!(IdeDeviceInfo, major_version) == 160);
    assert!(size_of::<DskPart>() == 16);
    assert!(size_of::<Secteur0>() == 512);
    assert!(size_of::<IdeDevice>() == 144);
    assert!(size_of::<IdeController>() == 300);
    assert!(size_of::<AdresseMac>() == 6);
    assert!(size_of::<NetworkDev>() == 16);
    assert!(size_of::<EthDev>() == 28);
    assert!(offset_of!(EthDev, ip) == 16);
    assert!(offset_of!(EthDev, write) == 20);
    assert!(size_of::<PaquetEthernet>() == 14);
    assert!(size_of::<NetworkDriver>() == 20);
    assert!(size_of::<IpDev>() == 72);
    assert!(size_of::<PaquetIp>() == 20);
    assert!(size_of::<EnteteUdp>() == 8);
    assert!(size_of::<UdpSocket>() == 12);
    assert!(size_of::<UdpRequest>() == 16);
    assert!(size_of::<PaquetUdp>() == 12);
    assert!(size_of::<UdpCksum>() == 20);
    assert!(size_of::<Stat>() == 52);
    assert!(offset_of!(Stat, st_size) == 28);
    assert!(offset_of!(Stat, st_ctime) == 48);
    assert!(size_of::<Semaphore>() == 8);
    assert!(offset_of!(Semaphore, sid) == 4);
    assert!(size_of::<ProcInfo>() == 24);
    assert!(offset_of!(ProcInfo, state) == 20);
    assert!(size_of::<Fichier>() == 56);
    assert!(size_of::<VaList<'_>>() == size_of::<*mut c_char>());
};

pub type PrintFn = unsafe extern "C" fn(fmt: *const c_char, ...) -> c_int;

unsafe extern "C" {
    pub static barbux_pg_dir_addr: [u8; 0];
    pub static barbux_pg_table0_addr: [u8; 0];
    pub static barbux_pg_map_cache: [u8; 0];
    pub static ram_bitmap_entry0_addr: [u8; 0];
    pub static dynam_ram_offset_addr: [u8; 0];
    pub static stext: [u8; 0];
    pub static sbss: [u8; 0];
    pub static ebss: [u8; 0];
    pub static mut piletss_end: [c_int; 0];
    pub static mut tss_systeme: Tss;
    pub static user_text_addr: [u8; 0];
    pub static user_data_addr: [u8; 0];
    pub static user_const_data_addr: [u8; 0];
    pub static user_stack_addr: [u8; 0];
    pub static user_env_addr: [u8; 0];
    pub static mut core_drivers_beg: CoreDriver;
    pub static mut core_drivers_end: CoreDriver;
    pub static mut block_drivers_beg: BlockDriver;
    pub static mut block_drivers_end: BlockDriver;
    pub static mut char_drivers_beg: CharDriver;
    pub static mut char_drivers_end: CharDriver;
    pub static mut net_drivers_beg: NetworkDriver;
    pub static mut net_drivers_end: NetworkDriver;
    pub static mut fs_drivers_beg: FsDriver;
    pub static mut fs_drivers_end: FsDriver;

    pub fn do_cpuid(fn_id: u32, regs: *mut u32);
    pub fn cpuid_probe() -> c_int;
    pub fn get_ebp() -> *mut c_void;
    pub fn get_eflags() -> c_ulong;
    pub fn set_eflags(flags: c_ulong);
}
