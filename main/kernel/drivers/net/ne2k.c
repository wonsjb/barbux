/* $Id: ne2k.c,v 1.3 2006/01/14 15:16:42 barbux Exp $ */

#include <process.h>
#include <io.h>
#include <net.h>
#include <barbux.h>
#include <ne2k.h>

#define MONMAC "FE:FD:00:00:00:01"

#define ENISR_RESET      0x80    /* Reset completed */

#define NE_BASE  	0x280
#define NE_CMD          0x00
#define NE_DATAPORT     0x10    /* NatSemi-defined port window offset. */
#define NE_RESET        0x1f    /* Issue a read to reset, a write to clear. */
#define NE_IO_EXTENT    0x20

#define NESM_START_PG   0x40    /* First page of TX buffer */
#define NESM_STOP_PG    0x80    /* Last page +1 of RX ring */

#define EI_SHIFT(x)     (x)

/* Some generic ethernet register configurations. */
#define E8390_TX_IRQ_MASK       0xa     /* For register EN0_ISR */
#define E8390_RX_IRQ_MASK       0x5
#define E8390_RXCONFIG          0x4     /* EN0_RXCR: broadcasts, no multicast,errors */
#define E8390_RXOFF             0x20    /* EN0_RXCR: Accept no packets */
#define E8390_TXCONFIG          0x00    /* EN0_TXCR: Normal transmit mode */
#define E8390_TXOFF             0x02    /* EN0_TXCR: Transmitter off */



/*  Register accessed at EN_CMD, the 8390 base addr.  */
#define E8390_STOP      0x01    /* Stop and reset the chip */
#define E8390_START     0x02    /* Start the chip, clear reset */
#define E8390_TRANS     0x04    /* Transmit a frame */
#define E8390_RREAD     0x08    /* Remote read */
#define E8390_RWRITE    0x10    /* Remote write  */
#define E8390_NODMA     0x20    /* Remote DMA */
#define E8390_PAGE0     0x00    /* Select page chip registers */
#define E8390_PAGE1     0x40    /* using the two high-order bits */
#define E8390_PAGE2     0x80    /* Page 3 is invalid. */

#define E8390_CMD       EI_SHIFT(0x00)  /* The command register (for all pages) */
/* Page 0 register offsets. */
#define EN0_CLDALO      EI_SHIFT(0x01)  /* Low byte of current local dma addr  RD */
#define EN0_STARTPG     EI_SHIFT(0x01)  /* Starting page of ring bfr WR */
#define EN0_CLDAHI      EI_SHIFT(0x02)  /* High byte of current local dma addr  RD */
#define EN0_STOPPG      EI_SHIFT(0x02)  /* Ending page +1 of ring bfr WR */
#define EN0_BOUNDARY    EI_SHIFT(0x03)  /* Boundary page of ring bfr RD WR */
#define EN0_TSR         EI_SHIFT(0x04)  /* Transmit status reg RD */
#define EN0_TPSR        EI_SHIFT(0x04)  /* Transmit starting page WR */
#define EN0_NCR         EI_SHIFT(0x05)  /* Number of collision reg RD */
#define EN0_TCNTLO      EI_SHIFT(0x05)  /* Low  byte of tx byte count WR */
#define EN0_FIFO        EI_SHIFT(0x06)  /* FIFO RD */
#define EN0_TCNTHI      EI_SHIFT(0x06)  /* High byte of tx byte count WR */
#define EN0_ISR         EI_SHIFT(0x07)  /* Interrupt status reg RD WR */
#define EN0_CRDALO      EI_SHIFT(0x08)  /* low byte of current remote dma address RD */
#define EN0_RSARLO      EI_SHIFT(0x08)  /* Remote start address reg 0 */
#define EN0_CRDAHI      EI_SHIFT(0x09)  /* high byte, current remote dma address RD */
#define EN0_RSARHI      EI_SHIFT(0x09)  /* Remote start address reg 1 */
#define EN0_RCNTLO      EI_SHIFT(0x0a)  /* Remote byte count reg WR */
#define EN0_RCNTHI      EI_SHIFT(0x0b)  /* Remote byte count reg WR */
#define EN0_RSR         EI_SHIFT(0x0c)  /* rx status reg RD */
#define EN0_RXCR        EI_SHIFT(0x0c)  /* RX configuration reg WR */
#define EN0_TXCR        EI_SHIFT(0x0d)  /* TX configuration reg WR */
#define EN0_COUNTER0    EI_SHIFT(0x0d)  /* Rcv alignment error counter RD */
#define EN0_DCFG        EI_SHIFT(0x0e)  /* Data configuration reg WR */
#define EN0_COUNTER1    EI_SHIFT(0x0e)  /* Rcv CRC error counter RD */
#define EN0_IMR         EI_SHIFT(0x0f)  /* Interrupt mask reg WR */
#define EN0_COUNTER2    EI_SHIFT(0x0f)  /* Rcv missed frame error counter RD */

#define ne2k_flags reg0

/* Bits in EN0_ISR - Interrupt status register */
#define ENISR_RX        0x01    /* Receiver, no error */
#define ENISR_TX        0x02    /* Transmitter, no error */
#define ENISR_RX_ERR    0x04    /* Receiver, with error */
#define ENISR_TX_ERR    0x08    /* Transmitter, with error */
#define ENISR_OVER      0x10    /* Receiver overwrote the ring */
#define ENISR_COUNTERS  0x20    /* Counters need emptying */
#define ENISR_RDC       0x40    /* remote dma complete */
#define ENISR_RESET     0x80    /* Reset completed */
#define ENISR_ALL       0x3f    /* Interrupts we will enable */

/* Bits in EN0_DCFG - Data config register */
#define ENDCFG_WTS      0x01    /* word transfer mode selection */
#define ENDCFG_BOS      0x02    /* byte order selection */

/* Page 1 register offsets. */
#define EN1_PHYS   EI_SHIFT(0x01)       /* This board's physical enet addr RD WR */
#define EN1_PHYS_SHIFT(i)  EI_SHIFT(i+1) /* Get and set mac address */
#define EN1_CURPAG EI_SHIFT(0x07)       /* Current memory page RD WR */
#define EN1_MULT   EI_SHIFT(0x08)       /* Multicast filter mask array (8 bytes) RD WR */
#define EN1_MULT_SHIFT(i)  EI_SHIFT(8+i) /* Get and set multicast filter */

/* Bits in received packet status byte and EN0_RSR*/
#define ENRSR_RXOK      0x01    /* Received a good packet */
#define ENRSR_CRC       0x02    /* CRC error */
#define ENRSR_FAE       0x04    /* frame alignment error */
#define ENRSR_FO        0x08    /* FIFO overrun */
#define ENRSR_MPA       0x10    /* missed pkt */
#define ENRSR_PHY       0x20    /* physical/multicast address */
#define ENRSR_DIS       0x40    /* receiver disable. set in monitor mode */
#define ENRSR_DEF       0x80    /* deferring */

/* Transmitted packet status, EN0_TSR. */
#define ENTSR_PTX 0x01  /* Packet transmitted without error */
#define ENTSR_ND  0x02  /* The transmit wasn't deferred. */
#define ENTSR_COL 0x04  /* The transmit collided at least once. */
#define ENTSR_ABT 0x08  /* The transmit collided 16 times, and was deferred. */
#define ENTSR_CRS 0x10  /* The carrier sense was lost. */
#define ENTSR_FU  0x20  /* A "FIFO underrun" occurred during transmit. */
#define ENTSR_CDH 0x40  /* The collision detect "heartbeat" signal was lost. */
#define ENTSR_OWC 0x80  /* There was an out-of-window collision. */

static int ne2k_pci_block_output(struct eth_dev * dev, int count,const unsigned char *buf);
static void NS8390_trigger_send(long e8390_base, unsigned int length,int start_page);

/* Hard reset the card.  This used to pause for the same period that a
   8390 reset command required, but that shouldn't be necessary. */
void ne2k_pci_reset_8390(long base)
{
        unsigned long reset_start_time = jiffies;

        printk("net0: Resetting the 8390 t=%ld...\n", jiffies);

        outb(inb(base + NE_RESET), NE_BASE + NE_RESET);

//        ei_status.txing = 0;
//        ei_status.dmaing = 0;

        /* This check _should_not_ be necessary, omit eventually. */
        while ((inb(base+EN0_ISR) & ENISR_RESET) == 0)
                if (jiffies - reset_start_time > 2) {
                        printk("%s: ne2k_pci_reset_8390() did not complete.\n","net0 *");
                        break;
                }
        outb(ENISR_RESET, base + EN0_ISR);   /* Ack intr. */
}
short SA_prom[32];
unsigned char mac[6];

void network_interrupt();
//static unsigned char *  buffer_ethernet;
static struct eth_dev * dev_irq;

void init_ne2k(struct eth_dev * dev)
{
   
	long ioaddr = dev->iobase ;
	int irq = dev->irq;
	int i;
	int reg0;
	struct adresse_mac mymac;

	reg0 = inb(ioaddr);
	
        /* Do a preliminary verification that we have a 8390. */
        {
                int regd;
                outb(E8390_NODMA+E8390_PAGE1+E8390_STOP, ioaddr + E8390_CMD);
                regd = inb(ioaddr + 0x0d);
                outb(0xff, ioaddr + 0x0d);
                outb(E8390_NODMA+E8390_PAGE0, ioaddr + E8390_CMD);
                inb(ioaddr + EN0_COUNTER0); /* Clear the counter by reading. */
                if (inb(ioaddr + EN0_COUNTER0) != 0) {
                        outb(reg0, ioaddr);
                        outb(regd, ioaddr + 0x0d);      /* Restore the old values. */
		    printk("verification 8390 echouée -- %d %d\n",regd,reg0);         
		}
        }
        /* Reset card. Who knows what dain-bramaged state it was left in. */
        {
                unsigned long reset_start_time = jiffies;

                outb(inb(ioaddr + NE_RESET), ioaddr + NE_RESET);

                /* This looks like a horrible timing loop, but it should never take
                   more than a few cycles.
                */
                while ((inb(ioaddr + EN0_ISR) & ENISR_RESET) == 0)
                        /* Limit wait: '2' avoids jiffy roll-over. */
                        if (jiffies - reset_start_time > 2) {
                                printk("Card failure (no reset ack).\n");
                        }
                outb(0xff, ioaddr + EN0_ISR);           /* Ack all intr. */
        }
        /* Read the 16 bytes of station address PROM.
           We must first initialize registers, similar to NS8390_init(eifdev, 0).
           We can't reliably read the SAPROM address without this.
           (I learned the hard way!). */
        {
                struct {unsigned char value, offset; } program_seq[] = {
                        {E8390_NODMA+E8390_PAGE0+E8390_STOP, E8390_CMD}, /* Select page 0*/
                        {0x49,  EN0_DCFG},      /* Set word-wide access. */
                        {0x00,  EN0_RCNTLO},    /* Clear the count regs. */
                        {0x00,  EN0_RCNTHI},
                        {0x00,  EN0_IMR},       /* Mask completion irq. */
                        {0xFF,  EN0_ISR},
                        {E8390_RXCONFIG, EN0_RXCR},        /* 0x20  Set to monitor */
                        {E8390_TXCONFIG, EN0_TXCR},        /* 0x02  and loopback mode. */
                        {32,    EN0_RCNTLO},
                        {0x00,  EN0_RCNTHI},
                        {0x00,  EN0_RSARLO},    /* DMA starting at 0x0000. */
                        {0x00,  EN0_RSARHI},
                        {E8390_RREAD+E8390_START, E8390_CMD},
                        
                };
                for (i = 0; i < sizeof(program_seq)/sizeof(program_seq[0]); i++)
                        outb(program_seq[i].value, ioaddr + program_seq[i].offset);

        }
        /* Note: all PCI cards have at least 16 bit access, so we don't have
           to check for 8 bit cards.  Most cards permit 32 bit access. */
                for(i = 0; i < 16 /*sizeof(SA_prom)*/; i++)
                        SA_prom[i] = inw(ioaddr + NE_DATAPORT);
	for(i = 0; i < 6 ; i++)
	{
	    mac[i]=((unsigned char*)SA_prom)[i<<1];
	}
		
//	for(i = 0; i < 32 /*sizeof(SA_prom)*/; i++)
//		    printk("%x ",(int)((char*)SA_prom)[i] & 0xff);
//	printk("\n");
        /* We always set the 8390 registers for word mode. */
        outb(0x49, ioaddr + EN0_DCFG);

	outb(E8390_NODMA+E8390_PAGE1+E8390_STOP, ioaddr + E8390_CMD);
	outb(0x50, ioaddr + EN1_CURPAG);

	for(i = 0; i < 6 ; i++) outb(mac[i],ioaddr + EN1_PHYS_SHIFT(i));
	
	outb(E8390_NODMA+E8390_PAGE0+E8390_STOP, ioaddr + E8390_CMD);
	outb(0x50, ioaddr + EN0_STARTPG);
	outb(0xa0, ioaddr + EN0_STOPPG);
	outb(0xa0, ioaddr + EN0_BOUNDARY);
	
	// mise en place des interruptions
	dev_irq=dev;		
	
	add_idt(0x20+irq,&network_interrupt);
	outb(inb_p(0x21)&~0xff,0x21);

	// je sais pas pourquois, mais l'irq 9 se trouve en irq1 slave
	outb(inb_p(0xa1)&~0xff,0xa1);
	outb(1,ioaddr + EN0_IMR);
    
	outb_p(0xff, ioaddr + EN0_ISR); /* Ack. all intrs. */

//	buffer_ethernet = kalloc(0x10000);
	
	mymac.a0=mac[0];
	mymac.a1=mac[1];
	mymac.a2=mac[2];
	mymac.a3=mac[3];
	mymac.a4=mac[4];
	mymac.a5=mac[5];

	dev->mac = mymac;

	dev->start_page=0x40;
	dev->write = ne2k_pci_block_output;

	// vil hack, on doit envoyer un paquet vers la carte avant que les interruption marchent
	ne2k_pci_block_output(dev,42,(unsigned char *) "ceci est un paquet débile contenant au moins 42 octets");
	
	printk("Carte Ne2k initialisée\nAdresse mac : %x:%x:%x:%x:%x:%x\n",
		((int) mac[0])&0xff,((int) mac[1])&0xff,((int) mac[2])&0xff,
		((int) mac[3])&0xff,((int) mac[4])&0xff,((int) mac[5])&0xff);
	
}

//static unsigned char paquet_arp[]={0xff,0xff,0xff,0xff,0xff,0xff,0xb0,0xc4,0x20,0,0,0,0x08,0x06,0,0x01,0x08,0,6,4,0,0x01,0xb0,0xc4,0x20,0,0,0,192,168,16,11,0,0,0,0,0,0,192,168,16,8};
//static unsigned char paquet_arp[]={0xff,0xff,0xff,0xff,0xff,0xff,0xfe,0xfd,0,0,0,0x01,0x08,0x06,0,0x01,0x08,0,6,4,0,0x01,0xfe,0xfd,0,0,0,1,10,0,0,2,0,0,0,0,0,0,10,0,0,1};

/*
int net_sem;
void testnet(struct eth_dev * dev)
{
    int i;
    net_sem=0;
    {
	printk("envoie de la requette arp\n");
	ne2k_pci_block_output(dev,42,paquet_arp);
//	printk("attente 1000000 cycles\n");
//	for(i=0; i<1000000; i++);
	while(net_sem==0);
	printk("lecture de la reponse arp\n");
//	ne2k_pci_block_input(60,buffer_ethernet,0x5000);
	for(i = 0; i < 42 ; i++)
		    printk("%x ",buffer_ethernet[i] );
    
	printk("l'adresse mac : %x:%x:%x:%x:%x:%x \n",buffer_ethernet[26],buffer_ethernet[27],buffer_ethernet[28],buffer_ethernet[29],buffer_ethernet[30],buffer_ethernet[31]);
    }
    while(1);
}
*/
static int ne2k_pci_block_output(struct eth_dev * dev, int count,const unsigned char *buf)
{
        long nic_base = dev->iobase;
        unsigned long dma_start;
	int i;
	int start_page = dev->start_page;

//	for(i = 0; i < count ; i++) printk("%x ",buf[i] );

//	printk("envoie de %d octets\n", count);
	
        /* On little-endian it's always safe to round the count up for
           word writes. */
//        if (ei_status.ne2k_flags & ONLY_32BIT_IO)
  //              count = (count + 3) & 0xFFFC;
  //      else
                if (count & 0x01)
                        count++;

        /* This *shouldn't* happen. If it does, it's the last thing you'll see */
   /*     if (ei_status.dmaing) {
                printk("%s: DMAing conflict in ne2k_pci_block_output."
                           "[DMAstat:%d][irqlock:%d]\n",
                           dev->name, ei_status.dmaing, ei_status.irqlock);
                return;
        }
        ei_status.dmaing |= 0x01;*/
        /* We should already be in page 0, but to be safe... */
        outb(E8390_PAGE0+E8390_START+E8390_NODMA, nic_base + NE_CMD);

#ifdef NE8390_RW_BUGFIX
        /* Handle the read-before-write bug the same way as the
           Crynwr packet driver -- the NatSemi method doesn't work.
           Actually this doesn't always work either, but if you have
           problems with your NEx000 this is better than nothing! */
        outb(0x42, nic_base + EN0_RCNTLO);
        outb(0x00, nic_base + EN0_RCNTHI);
        outb(0x42, nic_base + EN0_RSARLO);
        outb(0x00, nic_base + EN0_RSARHI);
        outb(E8390_RREAD+E8390_START, nic_base + NE_CMD);
#endif
        outb(ENISR_RDC, nic_base + EN0_ISR);

   /* Now the normal output. */
        outb(count & 0xff, nic_base + EN0_RCNTLO);
        outb(count >> 8,   nic_base + EN0_RCNTHI);
        outb(0x00, nic_base + EN0_RSARLO);
        outb(start_page, nic_base + EN0_RSARHI);
        outb(E8390_RWRITE+E8390_START, nic_base + NE_CMD);
	//        if (ei_status.ne2k_flags & ONLY_16BIT_IO) {
                outsw(nic_base + NE_DATAPORT, buf, count>>1);
/*        } else {
                outsl(NE_BASE + NE_DATAPORT, buf, count>>2);
                if (count & 3) {
                        buf += count & ~3;
                        if (count & 2)
                                outw(cpu_to_le16(*((u16*)buf)++), NE_BASE + NE_DATAPORT);
                }
        }*/

        dma_start = jiffies;

        while ((inb(nic_base + EN0_ISR) & ENISR_RDC) == 0)
	{
	    printk("%d\n",i);
                if (jiffies - dma_start > 2) {                  /* Avoid clock roll-over. */
                        printk("net0: timeout waiting for Tx RDC.\n");
//                        ne2k_pci_reset_8390(dev);
//                        NS8390_init(dev,1);
                        break;
                }
	}

        outb(ENISR_RDC, nic_base + EN0_ISR);    /* Ack intr. */
//        ei_status.dmaing &= ~0x01;
        

/*	outb(0,nic_base + 8 ); // RSAR0
	outb(0x40,nic_base + 9 ); //RSAR1
	outb(count & 0xff,nic_base + 0xa);         //RBCR0
	outb(count >> 8,nic_base + 0xb);         //RBCR1
	outb(0x1e, nic_base + NE_CMD); //devrais envoyer le paquet ....
*/

	NS8390_trigger_send(nic_base, count,0x40);

	return 0;
}
/* Trigger a transmit start, assuming the length is valid. 
   Always called with the page lock held */

static void NS8390_trigger_send(long e8390_base, unsigned int length,int start_page)
{
        outb_p(E8390_NODMA+E8390_PAGE0, e8390_base+E8390_CMD);

        if (inb_p(e8390_base) & E8390_TRANS)
        {
                printk("net 0: trigger_send() called with the transmitter busy.\n");
                return;
        }

	outb_p(length & 0xff, e8390_base + EN0_TCNTLO);
        outb_p(length >> 8, e8390_base + EN0_TCNTHI);
        outb_p(start_page, e8390_base + EN0_TPSR);
        outb_p(E8390_NODMA+E8390_TRANS+E8390_START, e8390_base+E8390_CMD);
//	outb(0x1e, e8390_base + NE_CMD); //devrais envoyer le paquet ....
}

static void ne2k_pci_block_input(struct eth_dev * dev,int count,unsigned char * buf, int ring_offset)
{
        long nic_base = dev->iobase;
	if(count==0) return;

        outb(E8390_NODMA+E8390_PAGE0+E8390_START, nic_base+ NE_CMD);
        outb(count & 0xff, nic_base + EN0_RCNTLO);
        outb(count >> 8, nic_base + EN0_RCNTHI);
        outb(ring_offset & 0xff, nic_base + EN0_RSARLO);
        outb(ring_offset >> 8, nic_base + EN0_RSARHI);
        outb(E8390_RREAD+E8390_START, nic_base + NE_CMD);

        insw(nic_base + NE_DATAPORT,buf,count>>1);
        if (count & 0x01) 
	{
	    buf[count-1] = inb(nic_base + NE_DATAPORT);
	}
        

//        outb(ENISR_RDC, nic_base + EN0_ISR);    /* Ack intr. */
}


void do_network()
{
    int curr_page;
    static int old_curr_page=0x50;
    int taille;
    int coupe=0;
    int ioaddr = dev_irq->iobase;
    struct eth_dev * dev;
    unsigned char * buf;
    
    dev = dev_irq;
   
    // get current page and set boundary
    outb(E8390_NODMA+E8390_PAGE1+E8390_STOP, ioaddr + E8390_CMD);
    curr_page = (int) inb(ioaddr + EN1_CURPAG);
    outb(E8390_NODMA+E8390_PAGE0+E8390_STOP, ioaddr + E8390_CMD);
    outb(curr_page, ioaddr + EN0_BOUNDARY);  
    
    if(curr_page>old_curr_page)
    {
	taille = curr_page-old_curr_page;
    }
    else
    {
	taille = 0xa0 - 0x50 - (old_curr_page - curr_page);
	coupe = 1;
    }

   // printk("Paquet recut, taille: %d curr: 0x%x old : 0x%x coupe: %d\n",taille,curr_page,old_curr_page,coupe);
    
    buf = (unsigned char *) get_net_buffer();
    
    if(coupe==0)
    {
	ne2k_pci_block_input(dev,taille*256,buf,old_curr_page*256);
    }
    else
    {
	ne2k_pci_block_input(dev,(0xa0-old_curr_page)*256,buf,curr_page*256);
	ne2k_pci_block_input(dev,(curr_page-0x50)*256,buf + (0xa0-old_curr_page)*256,curr_page*256);
    }
  
    decode_paquet(dev,buf, taille*256);
    
    old_curr_page = curr_page;
    outb_p(0x20,0xa0);
    outb_p(0x20,0x20);
    
    outb_p(0xff, ioaddr + EN0_ISR); /* Ack. all intrs. */
  //  net_sem = 1;
}
