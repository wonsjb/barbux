use core::ffi::{c_char, c_int, c_uint, c_void, VaList};
use core::mem::{offset_of, size_of};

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

pub const BARBUX_MAJOR_VERSION: c_int = 1;
pub const BARBUX_MINOR_VERSION: c_int = 0;
pub const BARBUX_PATCH_VERSION: c_int = 42;

pub const CPU_VENDOR_UNKNOWN: c_uint = 0;
pub const CPU_VENDOR_INTEL: c_uint = 1;
pub const CPU_VENDOR_AMD: c_uint = 2;

pub enum Space {}
pub enum BlockDev {}
pub enum FsDriver {}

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
    pub fichier: *mut *mut c_void,
    pub semaphore: c_int,
    pub vengence: Option<unsafe extern "C" fn()>,
    pub parent: *mut Process,
    pub signal_parent: c_int,
    pub implant: ProcMem,
    pub nb_fils: c_int,
    pub fils_waiting: *mut Process,
    pub wait_fils: c_int,
    pub mutex_wait: *mut c_void,
    pub mutex_wait2: *mut c_void,
    pub mutex_wait3: *mut c_void,
    pub ret_val: c_int,
    pub wait_for_wait: c_int,
    pub value: *mut c_void,
    pub space: *mut Space,
    pub fifo: *mut c_void,
    pub _errno: c_int,
    pub error_desc: *mut c_char,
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

const _: () = {
    assert!(size_of::<*const u8>() == 4);
    assert!(size_of::<c_int>() == 4);
    assert!(size_of::<c_long>() == 4);
    assert!(size_of::<TrapFrame>() == 68);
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
    assert!(size_of::<E820Entry>() == 20);
    assert!(size_of::<MemInfo>() == 668);
    assert!(offset_of!(MemInfo, heap_pages) == 656);
    assert!(offset_of!(MemInfo, used_pages) == 660);
    assert!(size_of::<BlockDriver>() == 20);
    assert!(offset_of!(BlockDriver, get_device) == 12);
    assert!(size_of::<VaList<'_>>() == size_of::<*mut c_char>());
};

pub type PrintFn = unsafe extern "C" fn(fmt: *const c_char, ...) -> c_int;

unsafe extern "C" {
    pub static mut current: *mut Process;
    pub static console_initialized: c_int;
    pub static minfo: MemInfo;
    pub static barbux_pg_dir_addr: [u8; 0];

    pub fn mm_init();
    pub fn traps_init();
    pub fn init_interrupt();
    pub fn cpu0_init(cpu: *mut Cpu);
    pub fn cpu_print(cpu: *mut Cpu);
    pub fn mb_load_modules(mbi: *mut MultibootInfo) -> c_int;

    pub fn bmodules_init();
    pub fn kalloc_init() -> c_int;
    pub fn init_video();
    pub fn clear();
    pub fn init_console();
    pub fn printk(fmt: *const c_char, ...) -> c_int;
    pub fn printk_r(fmt: *const c_char, ...) -> c_int;
    pub fn early_printk(fmt: *const c_char, ...) -> c_int;
    pub fn print_mem_infos();
    pub fn init_scheduling();
    pub fn kernel_thread(func: unsafe extern "C" fn()) -> c_int;
    pub fn kschedule();

    pub fn init_clavier();
    pub fn vfs_init() -> c_int;
    pub fn init_all_core_drivers();
    pub fn init_all_fs_drivers();
    pub fn init_all_block_drivers();
    pub fn init_all_network_drivers();
    pub fn init_all_char_drivers();
    pub fn get_fs_by_name(name: *const c_char) -> *mut FsDriver;
    pub fn get_block_driver_by_name(name: *const c_char) -> *mut BlockDriver;
    pub fn vfs_mount(dest: *const c_char, fs: *mut FsDriver, device: *mut BlockDev) -> c_int;
    pub fn fork_exec(name: *const c_char, console: c_int, block: c_int) -> c_int;
    pub fn process_exit(p: *mut Process);

    pub fn mm_get_phys_cr3(uspace: *mut Space) -> c_ulong;
    pub fn schedule_finish();

    pub fn print_call_trace(ebp: *mut c_void, printfn: PrintFn);
    pub fn vsprintf(buf: *mut c_char, fmt: *const c_char, args: VaList<'_>) -> c_int;
    pub fn memset(s: *mut c_void, c: c_int, n: usize) -> *mut c_void;
}
