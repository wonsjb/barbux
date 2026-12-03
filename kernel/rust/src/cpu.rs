use core::ffi::c_int;
use core::ptr;

use crate::arch::x86_32::i386_cpu::cpu_print;
use crate::ffi::{Cpu, MAX_CPUS};

#[unsafe(no_mangle)]
pub static mut cpu_table: [*mut Cpu; MAX_CPUS] = [ptr::null_mut(); MAX_CPUS];

#[unsafe(no_mangle)]
pub static mut cpu_count: c_int = 0;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpu_add(cpu: *mut Cpu) -> c_int {
    unsafe {
        if (cpu_count as usize) >= MAX_CPUS {
            return cpu_count;
        }
        (*cpu).id = cpu_count;
        cpu_table[cpu_count as usize] = cpu;
        cpu_count += 1;
        cpu_count
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpus_print() {
    unsafe {
        let mut i = 0;
        while i < cpu_count {
            cpu_print(cpu_table[i as usize]);
            i += 1;
        }
    }
}
