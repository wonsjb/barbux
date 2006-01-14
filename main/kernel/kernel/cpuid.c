/* $Id: cpuid.c,v 1.3 2006/01/14 16:03:30 rmp91 Exp $
 *
 * CPU Identification routines
 * 
 */

#include <stdio.h>
#include <string.h>
#include <btypes.h>
#include <barbux.h>
#include <cpuid.h>

struct cpuinfo cpuinfos;
void use_cpuid (void);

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


void identify_cpu (void)
{
	memset (&cpuinfos, 0, sizeof (struct cpuinfo));

	cpuinfos.x86 = cpuid_probe ();

	/* TODO: fill features manualy if no CPUID support */
	switch (cpuinfos.x86) {
		case 3:
			cpuinfos.vendor_name = "Intel";
			cpuinfos.model_name = "386";
			break;
		
		case 4:
			cpuinfos.vendor_name = "Intel";
			cpuinfos.model_name = "486 w/o CPUID support";
			break;

		case 5:
			use_cpuid ();
			break;

		default:
			break;
	}
}


void use_cpuid (void)
{
	uint32_t regs[4];
	uint32_t *p;

	do_cpuid (0x0, regs);

	cpuinfos.max_cpuid = (uint8_t) (regs[0] & 0xff);

	p = (uint32_t *) &(cpuinfos.vendor_str);
	*p++ = regs[1];
	*p++ = regs[3];
	*p++ = regs[2];

	do_cpuid (0x80000000, regs);
	cpuinfos.max_ext_cpuid = (uint8_t) (regs[0] & 0xff);

	if (cpuinfos.max_cpuid >= 1) {
		do_cpuid (0x1, regs);

		cpuinfos.stepping = regs[0] & 0xf;
		cpuinfos.model = (regs[0] >> 4) & 0xf;
		cpuinfos.family = (regs[0] >> 8) & 0xf;
		
		cpuinfos.x86 = cpuinfos.family;
		
		cpuinfos.features = regs[3];

		cpuinfos.brand_id = regs[1] & 0xff;
		cpuinfos.cflush_sz = (regs[1] >> 8) & 0xff;
		cpuinfos.apic_id = (regs[1] >> 24) & 0xff;

		if (!strcmp (cpuinfos.vendor_str, "GenuineIntel")) {
			cpuinfos.vendor = CPU_VENDOR_INTEL;
			cpuinfos.vendor_name = "Intel";
			cpuinfos.type = (regs[0] >> 12) & 0x3;
			cpuinfos.ht_count = (regs[1] >> 16) & 0xff;
			cpuinfos.features &= INTEL_FEAT_MASK;
			cpuinfos.features2 = regs[2] & INTEL_FEAT2_MASK;

			switch (cpuinfos.family) {
				case 4:
					cpuinfos.model_name = intel_486[cpuinfos.model];
					break;
				case 5:
					cpuinfos.model_name = intel_586[cpuinfos.model];
					break;
				case 6:
					cpuinfos.model_name = intel_686[cpuinfos.model];
					break;
				case 15:
					cpuinfos.model_name = intel_p4[cpuinfos.model];
					break;
				default:
					break;
			};
		}

		else if (!strcmp (cpuinfos.vendor_str, "AuthenticAMD")) {
			cpuinfos.vendor = CPU_VENDOR_AMD;
			cpuinfos.vendor_name = "AMD";
			cpuinfos.features &= AMD_FEAT_MASK;

			switch (cpuinfos.family) {
				case 4:
					cpuinfos.model_name = amd_486[cpuinfos.model];
					break;
				case 5:
					cpuinfos.model_name = amd_k56[cpuinfos.model];
					break;
				case 6:
					cpuinfos.model_name = amd_k7[cpuinfos.model];
					break;
				case 15:
					cpuinfos.model_name = amd_64[cpuinfos.model];
					break;
				default:
					break;
			}
		}
	}
}

void print_cpuinfo (struct cpuinfo c)
{
	printk ("CPU: ");
	if (c.vendor_name)
		printk (c.vendor_name);
	else
		printk (*(c.vendor_str) ? c.vendor_str : "Unknown Vendor");

	printk (" %s\n", c.model_name ? c.model_name : "Unknown Model");


	if (c.max_cpuid >= 1) {
		int i, count;
		uint32_t val;
		const char **feat_table;

		printk ("CPU: Family %d, Model %d, Stepping %d\n", c.family, c.model, c.stepping);
		printk ("CPU: Ext cpuid support: %d\n", c.max_ext_cpuid);

		feat_table = features;
		printk ("CPU: Features: ");
		for (count = 15, i = 0, val = c.features; i < 32; i++, val >>= 1) {
			if (!(val & 0x1))
				continue;
			if (feat_table[i]) {
				count += strlen (feat_table[i]);

				if (count >= 80) {
					printk ("\nCPU: Features: ");
					count = 15 + strlen (feat_table[i]);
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

		if (cpuinfos.vendor == CPU_VENDOR_INTEL
			|| cpuinfos.vendor == CPU_VENDOR_AMD) {

			switch (cpuinfos.vendor) {
				case CPU_VENDOR_INTEL:
					feat_table = intel_features2;
					val = c.features2;
					break;

				case CPU_VENDOR_AMD:
					feat_table = amd_features2;
					val = c.features2 & AMD_FEAT2_MASK;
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
						printk ("\nCPU: Features: ");
						count = 15 + strlen (feat_table[i]);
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

		if (cpuinfos.vendor == CPU_VENDOR_INTEL &&
			CPU_HAS_FEATURE (cpuinfos, CPUID_FEAT_HTT) && cpuinfos.ht_count > 0)
			printk ("CPU: Intel Hyper Threading Technology: %d logical CPUs\n", cpuinfos.ht_count);
	}
}

