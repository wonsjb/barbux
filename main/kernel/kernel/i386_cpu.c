/* $Id: i386_cpu.c,v 1.2 2006/09/25 14:16:03 rmp91 Exp $ */

/*
 * i386_cpu.c
 *
 * i386 CPU handling
 * 
 */

#include <stdio.h>
#include <string.h>
#include <btypes.h>
#include <barbux.h>
#include <cpu.h>

/* CPUID and features probing */
static void cpuid_identify(struct cpu *);
static void cpuid_intel(struct cpu *, uint32_t *);
static void cpuid_amd(struct cpu *, uint32_t *);
static void cpuid_generic(struct cpu *, uint32_t *);

/* Features names */
static const char *features[32] = { "FPU", "VME", "DE", "PSE", "TSC", "MSR", "PAE", "MCE", "CX8", "APIC",
				NULL, "SEP", "MTRR", "PGE", "MCA", "CMOV", "PAT", "PSE-36", "PSN", "CLFSH",
				NULL, "DS", "ACPI", "MMX", "FXSR", "SSE", "SSE2", "SS", "HTT", "TM", NULL, "PBE"
				};

static const char *intel_features2[32] = { "SSE3", NULL, NULL, "MONITOR", "DS-CPL", NULL, NULL, "EIST", "TM2", NULL,
				"CID", NULL, NULL, NULL, "xPTR", NULL,
				};

static const char *amd_features2[32] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
				NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "MP",
				"NX", NULL, "AMDMMX", NULL, NULL, NULL, NULL, NULL, NULL, "LM",
				"3DNOW2", "3DNOW"
				};

/* Model names */
static const char *intel_486[] = {
		"486 DX-25/33", 
		"486 DX-50", 
		"486 SX", 
		"486 DX/2", 
		"486 SL", 
		"486 SX/2", 
		"486 DX/2-WB", 
		"486 DX/4", 
		"486 DX/4-WB"
};

static const char *intel_586[] = {
		"Pentium 60/66 A-step", 
		"Pentium 60/66", 
		"Pentium 75 - 200",
		"OverDrive PODP5V83", 
		"Pentium MMX",
		NULL,
		NULL,
		"Mobile Pentium 75 - 200", 
		"Mobile Pentium MMX"
};

static const char *intel_686[] = {
		"Pentium Pro A-step",
		"Pentium Pro", 
		NULL,
		"Pentium II (Klamath)", 
		"Pentium II (Deschutes)", 
		"Pentium II (Deschutes)", 
		"Mobile Pentium II",
		"Pentium III (Katmai)", 
		"Pentium III (Coppermine)", 
		NULL,
		"Pentium III (Cascades)",
		"Pentium III (Tualatin)"
};

static const char *intel_p4[] = {
		"Pentium 4 (Unknown)",
		"Pentium 4 (Willamette)",
		"Pentium 4 (Northwood)",
		NULL,
		"Pentium 4 (Foster)",
		"Pentium 4 (Foster)"
};


static const char *amd_486[] = {
		"Am486 or Am5x86"
};

static const char *amd_k56[] = {
		"K5 Model 0",
		"K5 Model 1",
		"K5 Model 2",
		"K5 Model 3",
		NULL,
		NULL,
		"K6 Model 6",
		"K6 Model 7",
		"K6-2",
		"K6-III"
};

static const char *amd_k7[] = {
		NULL,
		"Athlon Model 1",
		"Athlon Model 2",
		"Duron Model 3",
		"Athlon Model 4",
		NULL,
		"Athlon MP, Athlon XP, Duron or Mobile Athlon 4",
		"Duron or Mobile Duron Model 7",
		"Athlon XP or Athlon MP Model 8",
		NULL,
		"Athlon XP-M, Athlon MP-M, Athlon XP or Athlon MP" 
};

static const char *amd_64[] = {
	NULL,
	NULL,
	NULL,
	NULL,
	"Athlon 64",
	"Opteron"
};


/*
 * cpu_idenfity()
 *
 * Probe the current running CPU and fill cpu->cpuinfo accordingly
 */

void cpu_identify (struct cpu *cpu)
{
	memset (&cpu->infos, 0, sizeof (struct cpuinfo));

	cpu->infos.x86 = cpuid_probe ();

	/* TODO: fill features manualy if no CPUID support */
	switch (cpu->infos.x86) {
		case 3:
			cpu->infos.vendor_name = "Intel";
			cpu->infos.model_name = "386";
			break;
		
		case 4:
			cpu->infos.vendor_name = "Intel";
			cpu->infos.model_name = "486 w/o CPUID support";
			break;

		case 5:
			cpuid_identify (cpu);
			break;

		default:
			break;
	}
}

/*
 * cpuid_idenfity()
 *
 * Use CPUID instruction to get exhaustive model and features list.
 */

static void cpuid_identify (struct cpu *cpu)
{
	uint32_t regs[4];
	uint32_t *p;

	do_cpuid (0x0, regs);

	cpu->infos.max_cpuid = (uint8_t) (regs[0] & 0xff);

	p = (uint32_t *) &(cpu->infos.vendor_str);
	*p++ = regs[1];
	*p++ = regs[3];
	*p++ = regs[2];

	do_cpuid (0x80000000, regs);
	cpu->infos.max_ext_cpuid = (uint8_t) (regs[0] & 0xff);

	if (cpu->infos.max_cpuid >= 1) {
		do_cpuid (0x1, regs);

		cpu->infos.stepping = regs[0] & 0xf;
		cpu->infos.model = (regs[0] >> 4) & 0xf;
		cpu->infos.family = (regs[0] >> 8) & 0xf;
		
		cpu->infos.x86 = cpu->infos.family;
		
		cpu->infos.features = regs[3];

		cpu->infos.brand_id = regs[1] & 0xff;
		cpu->infos.cflush_sz = (regs[1] >> 8) & 0xff;
		cpu->infos.apic_id = (regs[1] >> 24) & 0xff;

		if (!strcmp (cpu->infos.vendor_str, "GenuineIntel"))
			cpuid_intel(cpu, regs);
		else if (!strcmp (cpu->infos.vendor_str, "AuthenticAMD"))
			cpuid_amd(cpu, regs);
		else
			cpuid_generic(cpu, regs);
			
		/* Try to read brand string */
		do_cpuid (0x80000000, regs);
		if (regs[0] >= 0x80000004) {
			do_cpuid (0x80000002, regs);
			memcpy (cpu->infos.brand_str, regs, 4 * sizeof(int));
			do_cpuid (0x80000003, regs);
			memcpy (cpu->infos.brand_str + (4 * sizeof(int)), regs, 4 * sizeof(int));
			do_cpuid (0x80000004, regs);
			memcpy (cpu->infos.brand_str + (8 * sizeof(int)), regs, 4 * sizeof(int));
		}
	}
}

/* Intel specific model/features probing */
static void cpuid_intel (struct cpu *cpu, uint32_t *regs)
{
	cpu->infos.vendor = CPU_VENDOR_INTEL;
	cpu->infos.vendor_name = "Intel";
	cpu->infos.type = (regs[0] >> 12) & 0x3;
	cpu->infos.ht_count = (regs[1] >> 16) & 0xff;
	cpu->infos.features &= INTEL_FEAT_MASK;
	cpu->infos.features2 = regs[2] & INTEL_FEAT2_MASK;

	switch (cpu->infos.family) {
		case 4:
			cpu->infos.model_name = intel_486[cpu->infos.model];
			break;
		case 5:
			cpu->infos.model_name = intel_586[cpu->infos.model];
			break;
		case 6:
			cpu->infos.model_name = intel_686[cpu->infos.model];
			break;
		case 15:
			cpu->infos.model_name = intel_p4[cpu->infos.model];
			break;
		default:
			break;
	}
}

/* AMD specific model/features probing */
static void cpuid_amd (struct cpu *cpu, uint32_t *regs)
{
	cpu->infos.vendor = CPU_VENDOR_AMD;
	cpu->infos.vendor_name = "AMD";
	cpu->infos.features &= AMD_FEAT_MASK;

	switch (cpu->infos.family) {
		case 4:
			cpu->infos.model_name = amd_486[cpu->infos.model];
			break;
		case 5:
			cpu->infos.model_name = amd_k56[cpu->infos.model];
			break;
		case 6:
			cpu->infos.model_name = amd_k7[cpu->infos.model];
			break;
		case 15:
			cpu->infos.model_name = amd_64[cpu->infos.model];
			break;
		default:
			break;
	}
}

/* Generic i386 model/features probing */
static void cpuid_generic (struct cpu *cpu, uint32_t *regs)
{
	/* Nothing for now */
}

void cpu_print (struct cpu *cpu)
{
	printk ("cpu%d: ", cpu->id);
	if (cpu->infos.vendor_name)
		printk (cpu->infos.vendor_name);
	else
		printk (*(cpu->infos.vendor_str) ? cpu->infos.vendor_str : "Unknown Vendor");

	printk (" %s\n", cpu->infos.model_name ? cpu->infos.model_name : "Unknown Model");

	if (cpu->infos.max_cpuid >= 1) {
		int i, count;
		uint32_t val;
		const char **feat_table;

		printk ("cpu%d: Family %d, Model %d, Stepping %d\n", cpu->id, 
			cpu->infos.family, cpu->infos.model, cpu->infos.stepping);
		printk ("cpu%d: Ext cpuid support: %d\n", cpu->id, cpu->infos.max_ext_cpuid);

		feat_table = features;
		printk ("cpu%d: Features: ", cpu->id);
		for (count = 16, i = 0, val = cpu->infos.features; i < 32; i++, val >>= 1) {
			if (!(val & 0x1))
				continue;
			if (feat_table[i]) {
				count += strlen (feat_table[i]);

				if (count >= 80) {
					printk ("\nCPU%d: Features: ", cpu->id);
					count = 16 + strlen (feat_table[i]);
				}
				printk (feat_table[i]);

				printk (" ");
				count++;
			}
			else {
				printk ("\nUnknown/Reserved CPU Feature bit %d\n", i);
				count = 80;
			}
		}

		if (cpu->infos.vendor == CPU_VENDOR_INTEL
			|| cpu->infos.vendor == CPU_VENDOR_AMD) {

			switch (cpu->infos.vendor) {
				case CPU_VENDOR_INTEL:
					feat_table = intel_features2;
					val = cpu->infos.features2;
					break;

				case CPU_VENDOR_AMD:
					feat_table = amd_features2;
					val = cpu->infos.features2 & AMD_FEAT2_MASK;
					break;

				default:
					break;
			}

			for (i = 0; i < 32; i++, val >>= 1) {
				if (!(val & 0x1))
					continue;

				if (feat_table[i]) {
					count += strlen (feat_table[i]);

					if (count >= 80) {
						printk ("\ncpu%d: Features: ", cpu->id);
						count = 16 + strlen (feat_table[i]);
					}
					printk (feat_table[i]);

					printk (" ");
					count++;
				}
				else {
					printk ("\nUnknown/Reserved CPU Feature 2 bit %d\n", i);
					count = 80;
				}
			}
		}
		printk ("\n");

		if (cpu->infos.vendor == CPU_VENDOR_INTEL 
		    && CPU_HAS_FEATURE (cpu->infos, CPUID_FEAT_HTT)
		    && cpu->infos.ht_count > 0)
			printk ("cpu%d: Intel Hyper Threading Technology: %d logical CPUs\n", 
				cpu->id, cpu->infos.ht_count);
	}
}

/*
 * cpu0_init()
 *
 * Setup cpu0 for proper kernel operations
 */

void cpu0_init(struct cpu *cpu)
{
	cpu_identify(cpu);
	cpu_add(cpu);
}

/*
 * cpun_init()
 *
 * Setup a secondary cpu for proper kernel operations
 */

void cpun_init(struct cpu *cpu)
{
	cpu_identify(cpu);
	cpu_add(cpu);
}

