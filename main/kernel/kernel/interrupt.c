/* $Id: interrupt.c,v 1.7 2006/09/17 22:46:51 barbux Exp $ */

#include <process.h>
#include <io.h>
#include <console.h>
#include <mem.h>
#include <btypes.h>
#include <paging.h>

#define _set_gate(gate_addr,type,dpl,addr) \
    __asm__ __volatile__ ("movw %%dx,%%ax\n\t" \
                          "movw %2,%%dx\n\t" \
                          "movl %%eax,%0\n\t" \
                          "movl %%edx,%1" \
                          :"=m" (*((long *) (gate_addr))), \
                          "=m" (*(1+(long *) (gate_addr))) \
                          :"i" ((short) (0x8000+(dpl<<13)+(type<<8))), \
                          "d" ((char *) (addr)),"a" (0x10 << 16) \
                          :"ebx","ecx")

#define set_intr_gate(n,addr) \
    _set_gate(&idt[n],14,0,addr)

#define set_trap_gate(n,addr) \
    _set_gate(&idt[n],15,0,addr)

#define set_system_gate(n,addr) \
    _set_gate(&idt[n],15,3,addr)

#define set_call_gate(a,addr) \
    _set_gate(a,12,3,addr)

typedef struct desc_struct {
    unsigned long a,b;
} desc_table[256];


extern desc_table idt;

struct task_gate
{
    short reserved;
    short tss;
    char reserverd2;
    unsigned type:5;
    unsigned dpl:2;
    unsigned p:1;
    short reserved3;
};

struct interrupt_gate
{
    short offset1;
    short segment;
    unsigned reserved:5;
    unsigned type:3;
    unsigned type2:3;
    unsigned d:1;
    unsigned type3:1;
    unsigned dpl:2;
    unsigned p:1;
    short offset2;
};

struct trap_gate
{
    short offset1;
    short segment;
    unsigned reserved:5;
    unsigned type:3;
    unsigned type2:3;
    unsigned d:1;
    unsigned type3:1;
    unsigned dpl:2;
    unsigned p:1;
    short offset2;
};


struct locate_idt
{
    short limite;
    int base;
};

void * getpile(int sexe)
{
    void * aPile = &sexe ;
    return aPile;
}


void init_task_gate(struct task_gate * gate)
{
    gate->type=0x5;
}

void init_interrupt_gate(struct interrupt_gate * gate)
{
    gate->type=0x0;
    gate->type2=0x6;
    gate->type3=0;
}

void init_trap_gate(struct interrupt_gate * gate)
{
    gate->type=0x0;
    gate->type2=0x7;
    gate->type3=0;
}



//struct interrupt_gate idt[4];

void divide_zero();
/*void divide_zero()
  {
  do_divide_zero();
  }
  */
void do_divide_zero(void * addr,unsigned long code,struct process_context ebb)
{
    //__asm__("iret");
    get_system_cr3();
    //    panic("Division par zero");
    printk("Division par zero process numero %d killed\n",current->pid);
    affiche_process(&ebb);

    current->state=MORT;
    current->ttl=0;

    reschedule = 1;
    return;
    //    __asm__("iret");
}


void double_fault()
{
    get_system_cr3();
    panic("Double faute");
}

void seg_fault();

void do_seg_fault(void * addr,unsigned long code,struct process_context ebb)
{
    get_system_cr3();
    printk("Erreur de segmentation,process numero %d killed\n",current->pid);
    printk("Processus %s\n",(current->systeme==1)?"systeme":"user");
    printk("pile = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;
    affiche_process(&ebb);
    printk ("Addresse pointee: 0x%x\n", addr);
    printk ("Table: %d, Page: %d, Offset: %x\n", PAGE_DIR (addr), PAGE_TABLE (addr), PAGE_OFFSET (addr));
    printk ("Code d'erreur: 0x%x\n", code);
    printk("Causé par %s\n",((code & 1)==1)?"une violation de protection":"une page non presente");
    printk("Acces fautif : %s\n",((code & 2)==2)?"ecriture":"lecture");
    printk("Acces en mode %s\n",((code & 4)==4)?"user":"superviseur");
    printk("Faute %scausée par le bit reserved\n",((code & 8)==8)?"":"non ");
    printk("Scheduler : o%s\n",(scheduling==1)?"n":"ff");
    if ((code & 4)==0) kernel_panic();
    reschedule = 1;
    return;
}

void do_pge(void * addr,unsigned long code,struct process_context ebb)
{
    get_system_cr3();
    printk("Erreur de protection generale, process numero %d killed\n",current->pid);
    printk("Error code : %d (0x%x)\n",code,code);
    printk("Processus %s\n",(current->systeme==1)?"systeme":"user");

    printk("pile = %x \n",getpile(2));
    current->state=MORT;
    current->ttl=0;

    affiche_process(&ebb);
    if((ebb.cs & 3)==0) kernel_panic();

    reschedule = 1;
    //    panic("Erreur de protection generale");
    return;
}

void debug_exception()
{
    get_system_cr3();
    panic("Debug Exception");
}

void NMI_Interrupt()
{
    get_system_cr3();
    panic("NMI Interrupt");
}

void Breakpoint_Exception()
{
    get_system_cr3();
    panic("Breakpoint Exception");
}

void Overflow_Exception()
{
    get_system_cr3();
    panic("Overflow Exception");
}

void Range_Exceeded()
{
    get_system_cr3();
    panic("Range Exceeded");
}

void do_invalid_opcode(struct process_context ebb)
{
    char * a;
    get_system_cr3();
    affiche_process(&ebb);
    a=(char*) ebb.eip;
    printk("%x %x %x %x %x %x %x %x %x %x\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9]);
    panic("Invalid Opcode");
}

void Device_Not_Available()
{
    get_system_cr3();
    panic("Device Not Available");
}

void Segment_Overrun()
{
    get_system_cr3();
    panic("Segment Overrun");
}

void Invalid_TSS()
{
    get_system_cr3();
    panic("Invalid TSS");
}

void Segment_Not_Present()
{
    get_system_cr3();
    panic("Segment Not Present");
}

void Stack_Fault()
{
    get_system_cr3();
    panic("Stack Fault");
}

void Floating_Point_Error()
{
    get_system_cr3();
    panic("Floating-Point Error");
}

static char * video = (char) 0xb8000;

void appel_test()
{
    __asm__ ("mov 0x666,%%ecx":);
    get_system_cr3();
    outb(0x20,0x20);
    video[0]='B';
    //printk("coucou");
    get_user_cr3();
    __asm__("iret");
}

void clavier(void);

void init_interrupt()
{
    printk("Initialisation des interruptions\n");

    add_idt(0,&divide_zero);
    add_idt(1,&debug_exception);
    add_idt(2,&NMI_Interrupt);
    add_idt(3,&Breakpoint_Exception);
    add_idt(4,&Overflow_Exception);
    add_idt(5,&Range_Exceeded);
    add_idt(6,&invalid_opcode);
    add_idt(7,&Device_Not_Available);
    add_idt(8,&double_fault);
    add_idt(9,&Segment_Overrun);
    add_idt(10,&Invalid_TSS);
    add_idt(11,&Segment_Not_Present);
    add_idt(12,&Stack_Fault);
    add_idt(13, &pge);
    add_idt(14, &seg_fault);
    add_idt(16,&Floating_Point_Error);
    add_idt_user(0x69,&system_call);
    add_idt_user(0x68,&appel_test);
    __asm__("sti");
}

