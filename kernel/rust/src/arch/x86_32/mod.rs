pub mod boot;
pub mod cpuid;
pub mod debug;
pub mod entry;
pub mod features;
pub mod i386_cpu;
pub mod interrupt;
pub mod traps;

use core::arch::asm;
use core::ffi::{c_char, c_void};
use core::mem::size_of;
use core::ptr;

use crate::ffi::{
    barbux_pg_dir_addr, get_eflags, set_eflags, Cpu, CpuInfo, I386CpuData, IdtEntry,
    MultibootInfo, Process, TrapFrame, CPU_VENDOR_UNKNOWN, DEFAULT_EFLAGS, KERNEL_CS, KERNEL_DS,
    MULTIBOOT_BOOTLOADER_MAGIC, USER_CS, USER_DS,
};
use crate::klib::mem::memset;
use crate::kmain::command_line;
use crate::mm::memzone::mm_get_phys_cr3;
use crate::mm::pagination::mm_init;
use crate::module::mb_load_modules;
use crate::panic::panic;

use self::entry::schedule_finish;
use self::i386_cpu::cpu0_init;
use self::interrupt::init_interrupt;
use self::traps::traps_init;

unsafe extern "C" {
    static mut idtstore: IdtEntry;
}

static mut CPU0: Cpu = Cpu {
    id: 0,
    flags: 0,
    infos: CpuInfo {
        x86: 0,
        vendor_str: [0; 13],
        vendor: CPU_VENDOR_UNKNOWN,
        max_cpuid: 0,
        max_ext_cpuid: 0,
        typ: 0,
        family: 0,
        model: 0,
        stepping: 0,
        features: 0,
        features2: 0,
        brand_id: 0,
        cflush_sz: 0,
        ht_count: 0,
        apic_id: 0,
        tlb_info: [0; 4],
        brand_str: [0; 49],
        vendor_name: ptr::null(),
        model_name: ptr::null(),
    },
    data: I386CpuData { idt: 0, gdt: 0 },
};

#[unsafe(no_mangle)]
pub static mut idt: *mut IdtEntry = ptr::null_mut();

#[unsafe(no_mangle)]
pub static mut mbi: *mut MultibootInfo = ptr::null_mut();

#[inline(always)]
pub unsafe fn cli() {
    unsafe {
        asm!("cli", options(nomem, nostack, preserves_flags));
    }
}

#[inline(always)]
pub unsafe fn sti() {
    unsafe {
        asm!("sti", options(nomem, nostack, preserves_flags));
    }
}

#[inline(always)]
pub unsafe fn hlt() {
    unsafe {
        asm!("hlt", options(nomem, nostack, preserves_flags));
    }
}

#[inline(always)]
pub unsafe fn outb(val: u8, port: u16) {
    unsafe {
        asm!(
            "outb %al, %dx",
            in("al") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
}

#[inline(always)]
pub unsafe fn outb_p(val: u8, port: u16) {
    unsafe {
        asm!(
            "outb %al, %dx\n\tjmp 1f\n1:\tjmp 1f\n1:",
            in("al") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
}

#[inline(always)]
pub unsafe fn inb(port: u16) -> u8 {
    let val: u8;
    unsafe {
        asm!(
            "inb %dx, %al",
            out("al") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
    val
}

#[inline(always)]
pub unsafe fn inb_p(port: u16) -> u8 {
    let val: u8;
    unsafe {
        asm!(
            "inb %dx, %al\n\tjmp 1f\n1:\tjmp 1f\n1:",
            out("al") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
    val
}

#[inline(always)]
pub unsafe fn outw(val: u16, port: u16) {
    unsafe {
        asm!(
            "outw %ax, %dx",
            in("ax") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
}

#[inline(always)]
pub unsafe fn inw(port: u16) -> u16 {
    let val: u16;
    unsafe {
        asm!(
            "inw %dx, %ax",
            out("ax") val,
            in("dx") port,
            options(att_syntax, nomem, nostack, preserves_flags)
        );
    }
    val
}

#[inline]
pub unsafe fn insw(port: u16, addr: *mut c_void, count: u32) {
    let dst = addr as *mut u16;
    let mut i = 0;
    unsafe {
        while i < count as usize {
            ptr::write_unaligned(dst.add(i), inw(port));
            i += 1;
        }
    }
}

#[inline]
pub unsafe fn outsw(port: u16, addr: *const c_void, count: u32) {
    let src = addr as *const u16;
    let mut i = 0;
    unsafe {
        while i < count as usize {
            outw(ptr::read_unaligned(src.add(i)), port);
            i += 1;
        }
    }
}

#[inline(always)]
pub unsafe fn ltr(sel: u16) {
    unsafe {
        asm!("ltr {0:x}", in(reg) sel, options(att_syntax, nomem, nostack, preserves_flags));
    }
}

#[inline(always)]
pub unsafe fn get_cr2() -> u32 {
    let cr2: u32;
    unsafe {
        asm!("movl %cr2, {0:e}", out(reg) cr2, options(att_syntax, nomem, nostack, preserves_flags));
    }
    cr2
}

#[inline(always)]
pub unsafe fn get_cr3() -> u32 {
    let cr3: u32;
    unsafe {
        asm!("movl %cr3, {0:e}", out(reg) cr3, options(att_syntax, nomem, nostack, preserves_flags));
    }
    cr3
}

#[inline(always)]
pub unsafe fn set_cr3(cr3: u32) {
    unsafe {
        asm!("movl {0:e}, %cr3", in(reg) cr3, options(att_syntax, nostack, preserves_flags));
    }
}

#[inline(always)]
pub unsafe fn get_system_cr3() {
    unsafe {
        let dir = &raw const barbux_pg_dir_addr as usize as u32;
        set_cr3(dir);
    }
}

#[inline(always)]
pub unsafe fn get_user_cr3() {
    unsafe {
        let cur = crate::scheduler::current;
        if !cur.is_null() && !(*cur).space.is_null() {
            set_cr3(mm_get_phys_cr3((*cur).space));
        }
    }
}

#[inline(always)]
pub unsafe fn irq_disable() -> u32 {
    unsafe {
        let flags = get_eflags();
        cli();
        flags
    }
}

#[inline(always)]
pub unsafe fn irq_restore(flags: u32) {
    unsafe {
        set_eflags(flags);
    }
}

#[inline]
pub unsafe fn set_gate(n: usize, gate_type: u32, dpl: u32, addr: u32) {
    unsafe {
        let entry = idt.add(n);
        (*entry).a = (KERNEL_CS << 16) | (addr & 0x0000_ffff);
        (*entry).b = (addr & 0xffff_0000) | 0x8000 | ((dpl & 0x3) << 13) | ((gate_type & 0xf) << 8);
    }
}

#[inline]
pub unsafe fn set_intr_gate(n: usize, addr: unsafe extern "C" fn()) {
    unsafe {
        set_gate(n, 0xe, 0, addr as usize as u32);
    }
}

#[inline]
pub unsafe fn set_trap_gate(n: usize, addr: unsafe extern "C" fn()) {
    unsafe {
        set_gate(n, 0xf, 0, addr as usize as u32);
    }
}

#[inline]
pub unsafe fn set_system_gate(n: usize, addr: unsafe extern "C" fn()) {
    unsafe {
        set_gate(n, 0xf, 3, addr as usize as u32);
    }
}

unsafe fn mb_parse_cmdline() {
    unsafe {
        let dst = (&raw mut command_line) as *mut c_char;
        memset(dst as *mut c_void, 0, 256);

        if !mbi.is_null() && ((*mbi).flags & 0x4) != 0 && (*mbi).cmdline != 0 {
            let src = (*mbi).cmdline as *const c_char;
            let mut i = 0;
            while i < 255 {
                let ch = *src.add(i);
                *dst.add(i) = ch;
                if ch == 0 {
                    break;
                }
                i += 1;
            }
            *dst.add(255) = 0;
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn init_hardware_context(p: *mut Process, code_addr: u32, stack_addr: u32) {
    unsafe {
        let tf_addr = (*p).stack - (size_of::<TrapFrame>() + size_of::<u32>()) as u32;
        let tf = tf_addr as *mut TrapFrame;
        memset(tf as *mut c_void, 0, size_of::<TrapFrame>());

        let mut ptr_slot = (tf as *mut u32).sub(1);

        (*tf).esp = stack_addr;
        (*tf).eip = code_addr;
        (*tf).eflags = DEFAULT_EFLAGS;

        if (*p).kernel != 0 {
            (*tf).cs = KERNEL_CS;
            (*tf).ds = KERNEL_DS;
            (*tf).es = KERNEL_DS;
            (*tf).fs = KERNEL_DS;
            (*tf).gs = KERNEL_DS;
            (*tf).ss = KERNEL_DS;
            *ptr_slot = (&raw const barbux_pg_dir_addr) as usize as u32;
        } else {
            (*tf).cs = USER_CS;
            (*tf).ds = USER_DS;
            (*tf).es = USER_DS;
            (*tf).fs = USER_DS;
            (*tf).gs = USER_DS;
            (*tf).ss = USER_DS;
            *ptr_slot = mm_get_phys_cr3((*p).space);
        }

        ptr_slot = ptr_slot.sub(1);
        *ptr_slot = schedule_finish as *const () as usize as u32;

        ptr_slot = ptr_slot.sub(1);
        *ptr_slot = 0;

        (*p).context.esp = ptr_slot as usize as u32;
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn setup_i386(magic: u32, mbi_ptr: *mut MultibootInfo) {
    unsafe {
        if magic != MULTIBOOT_BOOTLOADER_MAGIC {
            panic(c"Multiboot loader is mandatory for loading barbux".as_ptr());
        }

        let cpu0_ptr = &raw mut CPU0;
        memset(cpu0_ptr as *mut c_void, 0, size_of::<Cpu>());
        cpu0_init(cpu0_ptr);

        mbi = mbi_ptr;
        mb_parse_cmdline();

        mm_init();

        idt = &raw mut idtstore;
        traps_init();
        init_interrupt();
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn bmodules_startup() {
    unsafe {
        mb_load_modules(mbi);
    }
}
