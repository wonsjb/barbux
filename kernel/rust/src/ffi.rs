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

pub enum BlockDev {}
pub enum FsDriver {}
pub enum Stat {}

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
pub struct BlockDriver {
    pub name: *const c_char,
    pub init: Option<unsafe extern "C" fn(*mut BlockDriver) -> c_int>,
    pub close: Option<unsafe extern "C" fn(*mut BlockDriver) -> c_int>,
    pub get_device: Option<unsafe extern "C" fn(*const c_char, *mut BlockDriver) -> *mut BlockDev>,
    pub next: *mut BlockDriver,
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
    assert!(size_of::<VaList<'_>>() == size_of::<*mut c_char>());
};

pub type PrintFn = unsafe extern "C" fn(fmt: *const c_char, ...) -> c_int;

unsafe extern "C" {
    pub static console_initialized: c_int;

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

    pub fn init_video();
    pub fn clear();
    pub fn init_console();
    pub fn printk(fmt: *const c_char, ...) -> c_int;
    pub fn printk_r(fmt: *const c_char, ...) -> c_int;
    pub fn early_printk(fmt: *const c_char, ...) -> c_int;

    pub fn init_clavier();
    pub fn vfs_init() -> c_int;
    pub fn init_all_fs_drivers();
    pub fn init_all_block_drivers();
    pub fn init_all_network_drivers();
    pub fn init_all_char_drivers();
    pub fn get_fs_by_name(name: *const c_char) -> *mut FsDriver;
    pub fn get_block_driver_by_name(name: *const c_char) -> *mut BlockDriver;
    pub fn vfs_mount(dest: *const c_char, fs: *mut FsDriver, device: *mut BlockDev) -> c_int;
    pub fn vfs_open(fich: *mut Fichier, name: *const c_char, open_type: c_int) -> c_int;

    pub fn create_fichier(proc_p: *mut Process) -> c_int;
    pub fn detruire_fichier(dest: *mut Process) -> c_int;

    pub fn pic_get_base() -> c_int;
    pub fn pic_enable_interrupt(number: c_uint);
    pub fn pic_ack_interrupt(number: c_uint);

    pub fn do_cpuid(fn_id: u32, regs: *mut u32);
    pub fn cpuid_probe() -> c_int;
    pub fn get_ebp() -> *mut c_void;
    pub fn get_eflags() -> c_ulong;
    pub fn set_eflags(flags: c_ulong);
}
