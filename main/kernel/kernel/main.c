/* $Id: main.c,v 1.17 2006/10/21 14:33:35 rmp91 Exp $ */

#include <string.h>
#ifndef BVM
#include <mem.h>
#endif
#include <process.h>
#include <cpu.h>
#include <console.h>
#include <kalloc.h>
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

#define CHECK_FLAG(flags,bit) ((flags) & (1 << (bit)))

char command_line[256];

void init_start();
void kernel_idle();
static void print_banner(void);

/*
 * main()
 *
 * Arch-independent startup function
 */

void main(void)
{
    /* No current process */
    current = NULL;

    /* Intialize the kernel module subsystem */
    bmodules_init();
    /* Initialize the dynamic memory allocator */
    kalloc_init ();

    /* Initialize the video driver */
    init_video();
    clear();
    /* Initialize the kernel console */
    init_console();
    /* Print Barbux banner & command line */ 
    print_banner();
    printk("Kernel command line: %s\n", command_line);

    /* Run modules loaded at boot time */
    bmodules_startup();

    /* Print CPUs */
    cpus_print();
#ifndef BVM
    /* Print memory statistics */
    print_mem_infos();
#else
    for(;;);
#endif

    /* Initialize the scheduler */
    init_scheduling();
    /* XXX: arch-dep fix: fake a clock interrupt */
    __asm__("int $0x20");

    /* Create process 1 (init) */
    kernel_thread(init_start);
    /* and let it handle the rest... */
    kernel_idle();
    /* NOTREACHED */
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

