#define BARBUX_BANNER "\033\006Barbux\033\007 version \033\0051.0.0\033\007 en cours de chargement...\n"

#include <mem.h>
#include <process.h>
#include <fat12.h>
#include <stdio.h>
#include <floppy.h>
#include <mutex.h>
#include <vfs.h>
#include <devfs.h>

void gestion_disque();
void shell_lanceur();
void color_lanceur();
void test_divers();

int kernelc()
{
    int i,j,l=0;
    char * k = (char*)0x90000000;
    char a='0';
    char b='1';
    char *  mlop= "01";

    
    current = NULL;

//    while(1);
    init_kalloc();
    init_video();
    clear();
    init_console();
    printk(BARBUX_BANNER);

   init_interrupt(); 
    init_scheduling();
    
    __asm__("sti");
    __asm__("int $0x20");  // les threads ne marchent bien qu'apres
			   // un coup de scheduling
    init_scheduling2();
    init_clavier();

  //  while(1);
    
    
    init_net();

    init_hd();
   
    pid_gestion_disque=kernel_thread(gestion_disque,0x60000);


//    kernel_thread(test_divers,0x80000);

    
    kernel_thread(shell_lanceur,0x70000);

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
    printk(s);
    printk("\n");
    for(;;);
}
static char buffer[101];

void shell_lanceur()
{
    int i,j;
    char * buf;
    Vortex * Init;
   // test_floppy();
    current->priority=100;
/*    printk("Montage de la fat...\n");
    i=fat12_mount(NULL);
    if(i==0) printk("Montage OK\n");
    else printk("Montage ECHEC\n");*/

    printk("Montage de / ...\n");
    vfs_init();
    printk("Montage de /devfs ...\n");
    vfs_mount("/devfs",devfs_mount);
    printk("Montage de /floppy ...\n");
    vfs_mount("/floppy",fat12_mount);
	
    printk("recherche du shell...");
    i=openf("/login",&Init, 1);
    if(i==1) printk("OK\n");
    else printk("ECHEC (code %d)\n",i);

    buf = kalloc(Init->f12.taille);
    
    printk("lecture du shell (%doctets)...\n",Init->f12.taille);
    
    i=readf(Init,buf,Init->f12.taille);

    
    user_process(buf,Init->f12.taille,0);
   
    closef(&Init);
    kfree(buf);
    
   
    current->state=STOPPED; 
    current->ttl=0;
    __asm__("int $0x68");
    while (1); 
}

int test_open(int param,struct process * p,int type)
{
    printk("open : %d\n",param);
}

int fake_open(struct process * p,char * name,int type,struct vfs_rep * vfs)
{
    printk("fakeopen : %s\n",name);
}
    

int fake_mount(struct vfs_rep * racine)
{
    racine->open = fake_open;
}

void test_divers()
{

    int i;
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
