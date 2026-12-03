use core::ffi::{c_char, c_void};
use core::mem::size_of;
use core::ptr;

use crate::cpu::cpu_add;
use crate::drivers::console::printk;
use crate::ffi::{
    cpuid_probe, do_cpuid, Cpu, CpuInfo, AMD_FEAT2_MASK, AMD_FEAT_MASK, CPUID_FEAT_HTT,
    CPU_VENDOR_AMD, CPU_VENDOR_INTEL, INTEL_FEAT2_MASK, INTEL_FEAT_MASK,
};
use crate::klib::mem::{memcpy, memset};
use crate::list::{c_strcmp, c_strlen};

static FEATURES: [Option<&'static [u8]>; 32] = [
    Some(b"FPU\0"),
    Some(b"VME\0"),
    Some(b"DE\0"),
    Some(b"PSE\0"),
    Some(b"TSC\0"),
    Some(b"MSR\0"),
    Some(b"PAE\0"),
    Some(b"MCE\0"),
    Some(b"CX8\0"),
    Some(b"APIC\0"),
    None,
    Some(b"SEP\0"),
    Some(b"MTRR\0"),
    Some(b"PGE\0"),
    Some(b"MCA\0"),
    Some(b"CMOV\0"),
    Some(b"PAT\0"),
    Some(b"PSE-36\0"),
    Some(b"PSN\0"),
    Some(b"CLFSH\0"),
    None,
    Some(b"DS\0"),
    Some(b"ACPI\0"),
    Some(b"MMX\0"),
    Some(b"FXSR\0"),
    Some(b"SSE\0"),
    Some(b"SSE2\0"),
    Some(b"SS\0"),
    Some(b"HTT\0"),
    Some(b"TM\0"),
    None,
    Some(b"PBE\0"),
];

static INTEL_FEATURES2: [Option<&'static [u8]>; 32] = [
    Some(b"SSE3\0"),
    None,
    None,
    Some(b"MONITOR\0"),
    Some(b"DS-CPL\0"),
    None,
    None,
    Some(b"EIST\0"),
    Some(b"TM2\0"),
    None,
    Some(b"CID\0"),
    None,
    None,
    None,
    Some(b"xPTR\0"),
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
];

static AMD_FEATURES2: [Option<&'static [u8]>; 32] = [
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    Some(b"MP\0"),
    Some(b"NX\0"),
    None,
    Some(b"AMDMMX\0"),
    None,
    None,
    None,
    None,
    None,
    None,
    Some(b"LM\0"),
    Some(b"3DNOW2\0"),
    Some(b"3DNOW\0"),
];

static INTEL_486: [Option<&'static [u8]>; 9] = [
    Some(b"486 DX-25/33\0"),
    Some(b"486 DX-50\0"),
    Some(b"486 SX\0"),
    Some(b"486 DX/2\0"),
    Some(b"486 SL\0"),
    Some(b"486 SX/2\0"),
    Some(b"486 DX/2-WB\0"),
    Some(b"486 DX/4\0"),
    Some(b"486 DX/4-WB\0"),
];

static INTEL_586: [Option<&'static [u8]>; 9] = [
    Some(b"Pentium 60/66 A-step\0"),
    Some(b"Pentium 60/66\0"),
    Some(b"Pentium 75 - 200\0"),
    Some(b"OverDrive PODP5V83\0"),
    Some(b"Pentium MMX\0"),
    None,
    None,
    Some(b"Mobile Pentium 75 - 200\0"),
    Some(b"Mobile Pentium MMX\0"),
];

static INTEL_686: [Option<&'static [u8]>; 12] = [
    Some(b"Pentium Pro A-step\0"),
    Some(b"Pentium Pro\0"),
    None,
    Some(b"Pentium II (Klamath)\0"),
    Some(b"Pentium II (Deschutes)\0"),
    Some(b"Pentium II (Deschutes)\0"),
    Some(b"Mobile Pentium II\0"),
    Some(b"Pentium III (Katmai)\0"),
    Some(b"Pentium III (Coppermine)\0"),
    None,
    Some(b"Pentium III (Cascades)\0"),
    Some(b"Pentium III (Tualatin)\0"),
];

static INTEL_P4: [Option<&'static [u8]>; 6] = [
    Some(b"Pentium 4 (Unknown)\0"),
    Some(b"Pentium 4 (Willamette)\0"),
    Some(b"Pentium 4 (Northwood)\0"),
    None,
    Some(b"Pentium 4 (Foster)\0"),
    Some(b"Pentium 4 (Foster)\0"),
];

static AMD_486: [Option<&'static [u8]>; 1] = [Some(b"Am486 or Am5x86\0")];

static AMD_K56: [Option<&'static [u8]>; 10] = [
    Some(b"K5 Model 0\0"),
    Some(b"K5 Model 1\0"),
    Some(b"K5 Model 2\0"),
    Some(b"K5 Model 3\0"),
    None,
    None,
    Some(b"K6 Model 6\0"),
    Some(b"K6 Model 7\0"),
    Some(b"K6-2\0"),
    Some(b"K6-III\0"),
];

static AMD_K7: [Option<&'static [u8]>; 11] = [
    None,
    Some(b"Athlon Model 1\0"),
    Some(b"Athlon Model 2\0"),
    Some(b"Duron Model 3\0"),
    Some(b"Athlon Model 4\0"),
    None,
    Some(b"Athlon MP, Athlon XP, Duron or Mobile Athlon 4\0"),
    Some(b"Duron or Mobile Duron Model 7\0"),
    Some(b"Athlon XP or Athlon MP Model 8\0"),
    None,
    Some(b"Athlon XP-M, Athlon MP-M, Athlon XP or Athlon MP\0"),
];

static AMD_64: [Option<&'static [u8]>; 6] = [
    None,
    None,
    None,
    None,
    Some(b"Athlon 64\0"),
    Some(b"Opteron\0"),
];

fn model_lookup(table: &[Option<&'static [u8]>], model: u8) -> *const c_char {
    match table.get(model as usize).and_then(|x| *x) {
        Some(s) => s.as_ptr() as *const c_char,
        None => ptr::null(),
    }
}

unsafe fn cpuid_intel(cpu: *mut Cpu, regs: &[u32; 4]) {
    unsafe {
        (*cpu).infos.vendor = CPU_VENDOR_INTEL;
        (*cpu).infos.vendor_name = c"Intel".as_ptr();
        (*cpu).infos.typ = ((regs[0] >> 12) & 0x3) as u8;
        (*cpu).infos.ht_count = ((regs[1] >> 16) & 0xff) as u8;
        (*cpu).infos.features &= INTEL_FEAT_MASK;
        (*cpu).infos.features2 = regs[2] & INTEL_FEAT2_MASK;

        let model = (*cpu).infos.model;
        (*cpu).infos.model_name = match (*cpu).infos.family {
            4 => model_lookup(&INTEL_486, model),
            5 => model_lookup(&INTEL_586, model),
            6 => model_lookup(&INTEL_686, model),
            15 => model_lookup(&INTEL_P4, model),
            _ => ptr::null(),
        };
    }
}

unsafe fn cpuid_amd(cpu: *mut Cpu, _regs: &[u32; 4]) {
    unsafe {
        (*cpu).infos.vendor = CPU_VENDOR_AMD;
        (*cpu).infos.vendor_name = c"AMD".as_ptr();
        (*cpu).infos.features &= AMD_FEAT_MASK;

        let model = (*cpu).infos.model;
        (*cpu).infos.model_name = match (*cpu).infos.family {
            4 => model_lookup(&AMD_486, model),
            5 => model_lookup(&AMD_K56, model),
            6 => model_lookup(&AMD_K7, model),
            15 => model_lookup(&AMD_64, model),
            _ => ptr::null(),
        };
    }
}

unsafe fn cpuid_identify(cpu: *mut Cpu) {
    let mut regs: [u32; 4] = [0; 4];

    unsafe {
        do_cpuid(0x0, regs.as_mut_ptr());
        (*cpu).infos.max_cpuid = (regs[0] & 0xff) as u8;

        let p = (*cpu).infos.vendor_str.as_mut_ptr() as *mut u32;
        ptr::write_unaligned(p, regs[1]);
        ptr::write_unaligned(p.add(1), regs[3]);
        ptr::write_unaligned(p.add(2), regs[2]);

        do_cpuid(0x8000_0000, regs.as_mut_ptr());
        (*cpu).infos.max_ext_cpuid = (regs[0] & 0xff) as u8;

        if (*cpu).infos.max_cpuid >= 1 {
            do_cpuid(0x1, regs.as_mut_ptr());

            (*cpu).infos.stepping = (regs[0] & 0xf) as u8;
            (*cpu).infos.model = ((regs[0] >> 4) & 0xf) as u8;
            (*cpu).infos.family = ((regs[0] >> 8) & 0xf) as u8;
            (*cpu).infos.x86 = (*cpu).infos.family;
            (*cpu).infos.features = regs[3];
            (*cpu).infos.brand_id = (regs[1] & 0xff) as u8;
            (*cpu).infos.cflush_sz = ((regs[1] >> 8) & 0xff) as u8;
            (*cpu).infos.apic_id = ((regs[1] >> 24) & 0xff) as u8;

            let vstr = (*cpu).infos.vendor_str.as_ptr();
            if c_strcmp(vstr, c"GenuineIntel".as_ptr()) == 0 {
                cpuid_intel(cpu, &regs);
            } else if c_strcmp(vstr, c"AuthenticAMD".as_ptr()) == 0 {
                cpuid_amd(cpu, &regs);
            }

            do_cpuid(0x8000_0000, regs.as_mut_ptr());
            if regs[0] >= 0x8000_0004 {
                let bptr = (*cpu).infos.brand_str.as_mut_ptr() as *mut c_void;
                do_cpuid(0x8000_0002, regs.as_mut_ptr());
                memcpy(bptr, regs.as_ptr() as *const c_void, 16);
                do_cpuid(0x8000_0003, regs.as_mut_ptr());
                memcpy(bptr.add(16), regs.as_ptr() as *const c_void, 16);
                do_cpuid(0x8000_0004, regs.as_mut_ptr());
                memcpy(bptr.add(32), regs.as_ptr() as *const c_void, 16);
            }
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpu_identify(cpu: *mut Cpu) {
    unsafe {
        memset(&raw mut (*cpu).infos as *mut c_void, 0, size_of::<CpuInfo>());
        (*cpu).infos.x86 = cpuid_probe() as u8;

        match (*cpu).infos.x86 {
            3 => {
                (*cpu).infos.vendor_name = c"Intel".as_ptr();
                (*cpu).infos.model_name = c"386".as_ptr();
            }
            4 => {
                (*cpu).infos.vendor_name = c"Intel".as_ptr();
                (*cpu).infos.model_name = c"486 w/o CPUID support".as_ptr();
            }
            5 => cpuid_identify(cpu),
            _ => {}
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpu_print(cpu: *mut Cpu) {
    unsafe {
        printk(c"cpu%d: ".as_ptr(), (*cpu).id);
        let vname = if !(*cpu).infos.vendor_name.is_null() {
            (*cpu).infos.vendor_name
        } else if (*cpu).infos.vendor_str[0] != 0 {
            (*cpu).infos.vendor_str.as_ptr()
        } else {
            c"Unknown Vendor".as_ptr()
        };
        let mname = if !(*cpu).infos.model_name.is_null() {
            (*cpu).infos.model_name
        } else {
            c"Unknown Model".as_ptr()
        };
        printk(c"%s %s\n".as_ptr(), vname, mname);

        if (*cpu).infos.max_cpuid >= 1 {
            printk(
                c"cpu%d: Family %d, Model %d, Stepping %d\n".as_ptr(),
                (*cpu).id,
                (*cpu).infos.family as u32,
                (*cpu).infos.model as u32,
                (*cpu).infos.stepping as u32,
            );

            printk(c"cpu%d: Features: ".as_ptr(), (*cpu).id);
            let mut count = 16usize;
            let mut val = (*cpu).infos.features;
            let mut i = 0;
            while i < 32 {
                if (val & 0x1) != 0 {
                    if let Some(feat) = FEATURES[i] {
                        let ptr = feat.as_ptr() as *const c_char;
                        let len = c_strlen(ptr);
                        count += len;
                        if count >= 80 {
                            printk(c"\nCPU%d: Features: ".as_ptr(), (*cpu).id);
                            count = 16 + len;
                        }
                        printk(c"%s ".as_ptr(), ptr);
                        count += 1;
                    } else {
                        printk(c"\nUnknown/Reserved CPU Feature bit %d\n".as_ptr(), i as u32);
                        count = 80;
                    }
                }
                i += 1;
                val >>= 1;
            }

            if (*cpu).infos.vendor == CPU_VENDOR_INTEL || (*cpu).infos.vendor == CPU_VENDOR_AMD {
                let (feat_table, mut val2) = if (*cpu).infos.vendor == CPU_VENDOR_INTEL {
                    (&INTEL_FEATURES2, (*cpu).infos.features2)
                } else {
                    (&AMD_FEATURES2, (*cpu).infos.features2 & AMD_FEAT2_MASK)
                };

                let mut j = 0;
                while j < 32 {
                    if (val2 & 0x1) != 0 {
                        if let Some(feat) = feat_table[j] {
                            let ptr = feat.as_ptr() as *const c_char;
                            let len = c_strlen(ptr);
                            count += len;
                            if count >= 80 {
                                printk(c"\ncpu%d: Features: ".as_ptr(), (*cpu).id);
                                count = 16 + len;
                            }
                            printk(c"%s ".as_ptr(), ptr);
                            count += 1;
                        } else {
                            printk(
                                c"\nUnknown/Reserved CPU Feature 2 bit %d\n".as_ptr(),
                                j as u32,
                            );
                            count = 80;
                        }
                    }
                    j += 1;
                    val2 >>= 1;
                }
            }

            printk(c"\n".as_ptr());

            if (*cpu).infos.vendor == CPU_VENDOR_INTEL
                && ((*cpu).infos.features & (1u32 << CPUID_FEAT_HTT)) != 0
                && (*cpu).infos.ht_count > 0
            {
                printk(
                    c"cpu%d: Intel Hyper Threading Technology: %d logical CPUs\n".as_ptr(),
                    (*cpu).id,
                    (*cpu).infos.ht_count as u32,
                );
            }
        }
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpu0_init(cpu: *mut Cpu) {
    unsafe {
        cpu_identify(cpu);
        cpu_add(cpu);
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cpun_init(cpu: *mut Cpu) {
    unsafe {
        cpu_identify(cpu);
        cpu_add(cpu);
    }
}
