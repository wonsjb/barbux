#define BARBUX_BANNER "\033\006Barbux\033\007 version \033\0051.0.0\033\007 en cours de chargement...\n"

#include <mem.h>
#include <io.h>
#include <process.h>
#include <fat12.h>
#include <stdio.h>
#include <floppy.h>
#include <mutex.h>
#include <vfs.h>
#include <devfs.h>
#include <console.h>
#include <kalloc.h>
#include <net.h>
#include <hdreg.h>
#include <bstdarg.h>
#include <vsprintf.h>

#ifdef NEWMM
#include <paging.h>
#endif

void gestion_disque();
void shell_lanceur();
void color_lanceur();
void test_divers();
void kernel_idle();
void early_printk (const char *fmt, ...);

int kernelc()
{
    #ifdef NEWMM
    void *start_page;
    uint32_t p;
    int i;
    uint32_t *ptr;
    #endif

    current = NULL;

    #ifdef NEWMM
    start_page = page_alloc_any ((pg_entry_t **) KERNEL_PG_DIR);
    for (i = 0, p = ((uint32_t) start_page) + PAGE_SIZE; i < 511; i++, p += PAGE_SIZE)
    	if (page_alloc ((pg_entry_t **) KERNEL_PG_DIR, (void *) p))
		panic ("kernelc(): mass alloc test failed");

    for (ptr = (uint32_t *) start_page, p = 0; p < 0x00080000; p++, ptr++)
	*ptr = i;
    for (ptr = (uint32_t *) start_page, p = 0; p < 0x00080000; p++, ptr++)
	if (*ptr != i)
		panic ("kernelc(): paging autotest failed");

    for (i = 0, p = ((uint32_t) start_page) + PAGE_SIZE; i < 511; i++, p += PAGE_SIZE)
    	page_free ((pg_entry_t **) KERNEL_PG_DIR, (void *) p);

    clear ();
    while (1);
    #endif

    init_kalloc();
    init_video();
    clear();
    init_console();
    printk(BARBUX_BANNER);

    print_mem_infos ();
    
    init_interrupt(); 
    init_scheduling();
    
    __asm__("sti");
    __asm__("int $0x20");  // les threads ne marchent bien qu'apres
			   // un coup de scheduling
    init_scheduling2();
    init_clavier();

  //  while(1);
    printk("Montage de / ...\n");
    vfs_init();
    printk("Montage de /devfs ...\n");
    vfs_mount("/devfs",devfs_mount);
    
    init_console_drivers();

    init_net();

    init_hd();
//    pid_gestion_disque=kernel_thread(gestion_disque,(void*)0x60000);


//    kernel_thread(test_divers,0x80000);

    
//  printk("coucou\n"); 
    #ifndef NEWMM
    kernel_thread(shell_lanceur,(void*)0x70000);
    #else
    /* Ne pas appeller init si on veut voire les msgs du kernel */
    printk ("Kernel idle.");
    #endif	/* NEWMM */
//  printk("coucou\n"); 

    kernel_idle();
    
    while(1);

}


void kernel_idle()
{
    while(1)
    {
    // mettre un code qui repose le cpu ici
    
	__asm__("hlt"); // par exemple
    }
}


void kernel_panic()
{
    printk("\nKernel Panic");
    for(;;);
}

void panic(char * s)
{
    if (console_initialized)
    	printk("Kernel panic : %s\n",s);
    else
	early_printk ("Kernel panic : %s", s);
    for(;;);
}

static char buf[512];

void early_printk (const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);

    clear ();
    early_print (buf);
}

//static char buffer[101];

void shell_lanceur()
{
    int i;
    char * buf;
    Vortex * Init;
    current->priority=100;

    printk("Montage de /floppy ...\n");
    vfs_mount("/floppy",fat12_mount);
	
    printk("recherche de init...");
    i=openf("/init",&Init, 1);
    if(i==1) printk("OK\n");
    else printk("ECHEC (code %d)\n",i);

    buf = kalloc(Init->f12.taille);
    
    printk("lecture de init (%doctets)...\n",Init->f12.taille);
    
//    printk("hello1\n");
    i=readf(Init,buf,Init->f12.taille);
//    printk("hello2\n");
    

    user_process(buf,Init->f12.taille,0);
//    printk("hello3\n");
   
    closef(&Init);

    kfree(buf);
    
  
    process_exit();
/*    current->state=MORT; 
    current->ttl=0;
    __asm__("int $0x68");
    while (1); */
}

int test_open(int param,struct process * p,int type)
{
    printk("open : %d\n",param);
    return 0;
}

int fake_open(struct process * p,char * name,int type,struct vfs_rep * vfs)
{
    printk("fakeopen : %s\n",name);
    return 0;
}
    

int fake_mount(struct vfs_rep * racine)
{
    racine->open = fake_open;
    return 0;
}

void test_divers()
{

    vfs_init();

    vfs_mount("/devfs",devfs_mount);
    vfs_mount("/fake",fake_mount);
    
    devfs_register("coucou",test_open,1);
    devfs_register("coucou2",test_open,2);
    devfs_register("coucou3",test_open,3);
    
    vfs_open(current,"/devfs/coucou",0);
    vfs_open(current,"/devfs/coucou3",0);
    vfs_open(current,"/devfs/",0);

    vfs_open(current,"/",0);
    
    vfs_open(current,"/fake/prout/caca",0);

   printk("mlop coucou\n");
    
    while (1); 
}
