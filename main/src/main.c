#define BARBUX_BANNER "\033\006Barbux\033\007 version \033\0051.0.0\033\007 en cours de chargement...\n"

#include <mem.h>
#include <process.h>
#include <fat12.h>
#include <stdio.h>
#include <floppy.h>
#include <mutex.h>

void gestion_disque();
void shell_lanceur();
void color_lanceur();
void fonction3();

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
    
   // kernel_thread(fonction3,0x60000);
    
    init_net();

    //    init_hd();
   
    pid_gestion_disque=kernel_thread(gestion_disque,0x60000);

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
    printk("Montage de la fat...\n");
    i=mount(0);
    if(i==0) printk("Montage OK\n");
    else printk("Montage ECHEC\n");
	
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

void fonction3()
{
    mutex_t mut;
    printk("coucou1\n");
    mutex_init(&mut,UNLOCKED);
    printk("mutex :%x state:%d wait:%x\n",mut,mut->state,mut->wait);
 
    
    mutex_lock(mut);
    printk("mutex :%x state:%d wait:%x\n",mut,mut->state,mut->wait);
    mutex_lock(mut);
    printk("mutex :%x state:%d wait:%x\n",mut,mut->state,mut->wait);
    
    while(1);
    
    
    while (1); 
}
