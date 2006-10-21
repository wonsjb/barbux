/* $Id: main.c,v 1.16 2006/10/21 13:18:15 rmp91 Exp $ */

#include <string.h>
#ifndef BVM
#include <mem.h>
#endif
#include <process.h>
#include <cpu.h>
#include <multiboot.h>
#include <console.h>
#include <kalloc.h>
#include <paging.h>
#include <io.h>
#include <vfs.h>
#include <core.h>
#include <block.h>
#include <char.h>
#include <fs.h>
#include <net.h>
#include <stat.h>
#include <panic.h>
#include <module.h>
#include <version.h>
#include <traps.h>
#include <idt.h>

#define CHECK_FLAG(flags,bit) ((flags) & (1 << (bit)))

char command_line[256];

void init_start();
void kernel_idle();
static void mb_parse_cmdline(struct multiboot_info *);
static void print_banner(void);

/* cpu0 struct is needed before malloc() is ready */
static struct cpu cpu0;
idt_entry_t *idt;
extern idt_entry_t idtstore;

int kernelc(unsigned long magic, multiboot_info_t * mbi)
{
    current = NULL;
    idt = (idt_entry_t *) &idtstore;

    /* First, get bootstrap cpu online */
    memset (&cpu0, 0, sizeof(struct cpu));
    cpu0_init(&cpu0);

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
    {
        panic("Multiboot loader is mandatory for loading barbux");
    }

    mb_parse_cmdline(mbi);

    bmodules_init();
#ifndef BVM
    mm_init ();
#endif

    kalloc_init ();

    init_video();
    clear();
    init_console();
    print_banner();

    printk("Kernel command line: %s\n", command_line);

    mb_load_modules(mbi);

    cpu_print(&cpu0);
#ifndef BVM
    print_mem_infos();
#else
    for(;;);
#endif

    traps_init();
    init_interrupt();
    init_scheduling();

    __asm__("sti");
    __asm__("int $0x20");  // les threads ne marchent bien qu'apres
    // un coup de scheduling

    // Now, we are in a good way to go to the first true thread

    kernel_thread(init_start);
    kernel_idle();

    while(1);

}

void kernel_idle()
{
    while(1)
    {
        // do nothing
        __asm__("hlt");
    }
}


void init_start()
{
    current->priority=100;
    init_clavier();

    printk("Montage de / ...\n");
    vfs_init();

    /*	
        printk("Montage de /devfs ...\n");
        vfs_mount("/devfs",devfs_mount,NULL);
        printk("Montage de /hd ... \n");
        vfs_mount("/hd", ext2_mount,NULL);
        */

    // Initialise everything ...
    init_all_core_drivers();
    init_all_fs_drivers();
    init_all_block_drivers();
    init_all_network_drivers();
    init_all_char_drivers();


    // TODO: get these values from kernel parameters
    const char * aBootFs = "vfat";
    const char * aBootDriver = "floppy";
    const char * aBootDevice = "floppy";
    const char * aBootLocation = "/floppy";
    const char * aInitFileName = "/floppy/init";

    printk("Trying to mount boot fs\n");
    printk("looking for boot fs : %s\n",aBootFs);
    struct fs_driver * fs_boot = get_fs_by_name(aBootFs);
    if(!fs_boot) panic("boot fs not found...");

    printk("looking for boot driver : %s\n",aBootDriver);
    struct block_driver * driver_boot = get_block_driver_by_name(aBootDriver);
    if(!driver_boot) panic("boot driver not found");

    printk("looking for boot device : %s\n",aBootDevice);
    struct block_dev * block_boot = driver_boot->get_device(aBootDevice,driver_boot);
    if(!block_boot) panic("boot device not found");

    int res = vfs_mount(aBootLocation, fs_boot, block_boot);
    if(res!=0) panic("cannot mount boot fs on boot device");

    printk("Looking for init binary : %s\n",aInitFileName);

    struct fichier aInitFile;
    aInitFile.owner = current;

    res = vfs_open(&aInitFile,aInitFileName,O_RDONLY);

    if (res != 0) panic("could not open init binary");



    struct stat aStat;
    res = aInitFile.fstat(&aStat,&aInitFile);
    if(res!=0) panic("could not get init binary size");

    ssize_t initSize = aStat.st_size;
    printk("size of %s file : %d\n", aInitFileName, initSize);
    if(initSize<0) panic("negative file size for init binary");

    // Alocation of the memory for the first process
    char * buf = kalloc(aStat.st_size);
    if(!buf) panic("cannot allocate memory to read init binary");

    res = aInitFile.read(buf, aStat.st_size ,&aInitFile);
    if(res!=initSize) panic("cannot read init binary");

#ifndef BVM 
    printk ("Kernel Heap usage: %d pages\n", minfo.heap_pages);
#endif

    int pid = user_process(buf,initSize,0);

    printk("Created init process number %d\n",pid);

    // do some clean up...
    aInitFile.close(&aInitFile);
    kfree(buf);

    process_exit();
}

/*
 * print_banner()
 *
 * Print the Barbux banner
 */

static void print_banner(void)
{
	printk("\033\006Barbux\033\007 version \033\005%d.%d.%d\033\007\n", BARBUX_MAJOR_VERSION,
		BARBUX_MINOR_VERSION, BARBUX_PATCH_VERSION);
	printk("Copyright (c) 2003-2006 The Barbux Team\n\n");
}


/*
 * mb_parse_commandline()
 * 
 * Parse multiboot command line
 */

static void mb_parse_cmdline(struct multiboot_info *mbi)
{
	memset(command_line, 0, 256);
	if (mbi->flags & 0x4)
		strcpy (command_line, (char *) mbi->cmdline);
	else
		strcpy (command_line, "");
	/* TODO */
}

