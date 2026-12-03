/* $Id: floppy.c,v 1.11 2006/11/11 16:50:43 rmp91 Exp $ */

#include <floppy.h>
#include <io.h>
#include <process.h>
#include <fat12.h>
#include <fichier.h>
#include <string.h>
#include <devfs.h>
#include <console.h>
#include <panic.h>
#include <kalloc.h>
#include <block.h>
#include <fichier.h>
#include <interrupt.h>
#include <pic.h>
/* globals */
//static IrqSave oldirq6;
//static IrqSave oldint1c;
static volatile int done = 0;
static int dchange = 0;
static int motor = 0;
static int mtick = 0;
static char status[7] = { 0,0,0,0,0,0,0 };
static unsigned char statsz = 0;
static char sr0 = 0;
static char fdc_track = 0xff;
static DrvGeom geometry = { DG144_HEADS,DG144_TRACKS,DG144_SPT };

static long tbaddr;    /* physical address of track buffer located below 1M */


/* prototypes */
void sendbyte(int byte);
int getbyte();
void floppy_interrupt(unsigned int interrupt, struct trap_frame *tf);
int waitfdc(int sensei);
int fdc_rw(int block,char *blockbuff,int read,int offset,int size,struct process * p,struct floppydev * device);

static struct floppydev device1;

static struct block_dev floppy_device_1;

static int floppy_devfs_open_block(struct fichier * fich, int type, struct block_dev * device);
static ssize_t floppy_read_block(struct block_dev*, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
static ssize_t floppy_write_block(struct block_dev*, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);



static int floppy_close_block(struct block_dev* device)
{
    return 0;
}


/* helper functions */


/* init driver */
static int init_floppy(struct block_driver* driver)
{
    int i;
    unsigned long flags;

    /* allocate track buffer (must be located below 1M) */
    tbaddr = alloc_dma_buffer(512);
    mutex_init(&(device1.mutex),UNLOCKED);

    register_irq(6,floppy_interrupt);
    printk("Floppy irq handler installed\n");

    reset(&device1);

    /* get floppy controller version */
    flags = irq_disable();
    sendbyte(CMD_VERSION);
    irq_restore(flags);
    i = getbyte();

    if (i == 0x80)
        printk("NEC765 controller found\n");
    else
        printk("enhanced controller found\n");
    log_disk(NULL,&device1);

    floppy_device_1.devfs_open = floppy_devfs_open_block;
    floppy_device_1.read = floppy_read_block;
    floppy_device_1.write = floppy_write_block;
    floppy_device_1.close = floppy_close_block;

    floppy_device_1.size = DG144_SPT * DG144_TRACKS * DG144_HEADS;
    floppy_device_1.bloc_size_bit = 9;
    floppy_device_1.bloc_size = 512;
    floppy_device_1.driver = driver;

    floppy_device_1.data = &device1;

    devfs_register_block("fd0", &floppy_device_1);

    return 0;
}

/* sendbyte() routine from intel manual */
void sendbyte(int byte)
{
    volatile int msr;
    int tmo;

    for (tmo = 0;tmo < 128;tmo++) {
        msr = inb(FDC_MSR);
        if ((msr & 0xc0) == 0x80) {
            outb_p(byte,FDC_DATA);
            return;
        }
        inb(0x80);   /* delay */
    }
}

/* getbyte() routine from intel manual */
int getbyte()
{
    volatile int msr;
    int tmo;

    for (tmo = 0;tmo < 128;tmo++) {
        msr = inb(FDC_MSR);
        if ((msr & 0xd0) == 0xd0) {
            return inb(FDC_DATA);
        }
        inb(0x80);   /* delay */
    }

    return -1;   /* read timeout */
}

/* this waits for FDC command to complete */
int waitfdc(int sensei)
{
    int time_out = 0;
    unsigned long flags;

    /* wait for IRQ6 handler to signal command finished */
    flags = irq_disable();
    if (!done) {
        time_out = go_to_sleep(1000); /* set timeout to 1 second */
    }
    if (done)
        time_out = 0;
    irq_restore(flags);

    /* read in command result bytes */
    statsz = 0;
    while ((statsz < 7) && (inb(FDC_MSR) & (1<<4))) {
        status[statsz++] = getbyte();
    }

    if (sensei) {
        /* send a "sense interrupt status" command */
        sendbyte(CMD_SENSEI);
        sr0 = getbyte();
        fdc_track = getbyte();
    }

    done = 0;

    if (time_out) {
        /* timed out! */
        if (inb(FDC_DIR) & 0x80)  /* check for diskchange */
            dchange = 1;

        return 0;
    } else
        return 1;
}

struct floppydev * get_floppy_by_irq(int irq)
{
    //TODO : recoder cette fonction
    return &device1;
}

/* This is the IRQ6 handler */
void floppy_interrupt(unsigned int interrupt, struct trap_frame *tf)
{
    struct floppydev * device;
    struct process *p;
    /* signal operation finished */
    done = 1;
    device=get_floppy_by_irq(interrupt);
    p = device->to_wake;
    device->to_wake = NULL;
    if (p)
       wake_up(p);
    
    /* EOI the PIC */
    pic_ack_interrupt(interrupt);
}



/*
 * converts linear block address to head/track/sector
 *
 * blocks are numbered 0..heads*tracks*spt-1
 * blocks 0..spt-1 are serviced by head #0
 * blocks spt..spt*2-1 are serviced by head 1
 *
 * WARNING: garbage in == garbage out
 */
void block2hts(int block,int *head,int *track,int *sector)
{
    *head = (block % (geometry.spt * geometry.heads)) / (geometry.spt);
    *track = block / (geometry.spt * geometry.heads);
    *sector = block % geometry.spt + 1;
}

/**** disk operations ****/

/* this gets the FDC to a known state */
void reset(struct floppydev * device)
{
    unsigned long flags;

    flags = irq_disable();
    /* stop the motor and disable IRQ/DMA */
    outb_p(0,FDC_DOR);

    mtick = 0;
    motor = 0;

    /* program data rate (500K/s) */
    outb_p(0,FDC_DRS);

    done = 0;
    device->to_wake=current;

    /* Reset ...*/
    /* re-enable IRQ/DMA */
    outb_p(0x0c,FDC_DOR);

    /* resetting triggered an interrupt - handle it */
    irq_restore(flags);
    waitfdc(1);
    {
        int i;
        for (i = 0; i < 3; i++) {
            sendbyte(CMD_SENSEI);
            sr0 = getbyte();
            if (sr0 != 0x80)
                fdc_track = getbyte();
        }
    }

    /* specify drive timings (got these off the BIOS) */
    sendbyte(CMD_SPECIFY);
    sendbyte(0xdf);  /* SRT = 3ms, HUT = 240ms */
    sendbyte(0x02);  /* HLT = 16ms, ND = 0 */

    /* clear "disk change" status */
    seek(1,device);
    recalibrate(device);

    dchange = 0;
}

/* this returns whether there was a disk change */
int diskchange(void)
{
    return dchange;
}

/* this turns the motor on */
void motoron(void)
{
    if (!motor) {
        outb_p(0x1c,FDC_DOR);
        uninterruptible_sleep(500); /* delay 500ms for motor to spin up */
        motor = 1;
    }
}

/* this turns the motor off */
void motoroff(void)
{
    /* XXX this suck! */
#if 0
    if (motor) {
        outb_p(0x0c,FDC_DOR);  /* turn off floppy motor */
        uninterruptible_sleep(500); /* delay 500ms for motor to spin up */
        motor = 0;
    }
#endif
}

void actual_turnoff(void)
{
    if (motor)
    {
        outb_p(0x0c,FDC_DOR);  /* turn off floppy motor */
        motor = 0;
    }
}

/* recalibrate the drive */
void recalibrate(struct floppydev * device)
{
    unsigned long flags;

    /* turn the motor on */
    motoron();

    /* send actual command bytes */
    flags = irq_disable();
    done = 0;
    device->to_wake=current;
    sendbyte(CMD_RECAL);
    sendbyte(0);
    irq_restore(flags);

    /* wait until seek finished */
    waitfdc(1);

    /* turn the motor off */
    motoroff();
}

/* seek to track (1 = OK, 0 = error) */
int seek(int track,struct floppydev * device)
{
    unsigned long flags;
    
    if (fdc_track == track)  /* already there? */
        return 1;

    motoron();

    /* send actual command bytes */
    flags = irq_disable();
    done = 0;
    device->to_wake=current;
    sendbyte(CMD_SEEK);
    sendbyte(0);
    sendbyte(track);
    irq_restore(flags);

    /* wait until seek finished */
    if (!waitfdc(1)) {
        printk("seek(): warning: floppy device timeout\n");
        return 0;     /* timeout! */
    }

    /* now let head settle for 15ms */
    uninterruptible_sleep(15);

    motoroff();

    /* check that seek worked */
    if ((sr0 != 0x20) || (fdc_track != track))
        return 0;
    else
        return 1;
}

/* checks drive geometry - call this after any disk change */
int log_disk(DrvGeom *g,struct floppydev * device)
{
    /* get drive in a known status before we do anything */
    reset(device);

    /* assume disk is 1.68M and try and read block #21 on first track */
    geometry.heads = DG168_HEADS;
    geometry.tracks = DG168_TRACKS;
    geometry.spt = DG168_SPT;

    if (read_block(20,NULL,device)) {
        /* disk is a 1.68M disk */
        if (g) {
            g->heads = geometry.heads;
            g->tracks = geometry.tracks;
            g->spt = geometry.spt;
        }
        return 1;
    }

    /* OK, not 1.68M - try again for 1.44M reading block #18 on first track */
    geometry.heads = DG144_HEADS;
    geometry.tracks = DG144_TRACKS;
    geometry.spt = DG144_SPT;

    if (read_block(17,NULL,device)) {
        /* disk is a 1.44M disk */
        if (g) {
            g->heads = geometry.heads;
            g->tracks = geometry.tracks;
            g->spt = geometry.spt;
        }
        return 1;
    }

    /* it's not 1.44M or 1.68M - we don't support it */
    return 0;
}

/* read block (blockbuff is 512 byte buffer) */
int read_block(int block,char *blockbuff,struct floppydev * device)
{
    int i;
    //    printk("read_block \n");
    //    printk("read_block block:%d buffer:0x%x floppy :0x%x\n",block,blockbuff,device);
    mutex_lock(device->mutex);
    //    printk("read_block 2\n");
    i=fdc_rw(block,blockbuff,1,0,512,NULL,device);
    //    printk("read_block 3\n");
    mutex_unlock(device->mutex);
    //    printk("read_block 4\n");
    return i;
}

/* write block (blockbuff is 512 byte buffer) */
int write_block(int block,char *blockbuff,struct floppydev * device)
{
    int i;
    mutex_lock(device->mutex);
    i=fdc_rw(block,blockbuff,0,0,512,NULL,device);
    mutex_unlock(device->mutex);
    return i;
}

ssize_t floppy_read(char * dest,ssize_t nb,struct fichier * fich)
{
    struct block_dev * device;

    device = (struct block_dev *) fich->data;

    ssize_t size = device->read(device,fich->owner,dest,0,fich->pos,nb);

    if(size<0)
    {
        return size;
    }

    fich->pos+=size;
    return size;
}

ssize_t floppy_write(const char * dest, ssize_t nb,struct fichier * fich)
{
    struct block_dev * device;

    device = (struct block_dev *) fich->data;

    ssize_t size = device->write(device,fich->owner,dest,0,fich->pos,nb);

    if(size<0)
    {
        return size;
    }

    fich->pos+=size;
    return size;
}

#define MIN(a,b) ((a<b)?a:b)

static ssize_t floppy_access_block(struct block_dev* device, struct process * p, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size, int read)
{
    off_t a_block_offset;
    off_t a_byte_offset;
    ssize_t a_block_number;
    ssize_t a_last_byte_size;
    compute_block_offset(block_offset,byte_offset,byte_size,device,&a_block_offset,&a_byte_offset,&a_block_number,&a_last_byte_size);

    char * a_buffer = (char*) buffer;

    size_t read_byte = 0;

    struct floppydev * a_device = (struct floppydev *) device->data;

    int res;

    if(a_byte_offset!=0)
    {
        mutex_lock(a_device->mutex);
        res=fdc_rw( a_block_offset,
                    a_buffer,
                    read,
                    a_byte_offset,
                    MIN((device->bloc_size - a_byte_offset),byte_size),
                    p,
                    a_device);
        mutex_unlock(a_device->mutex);
        if (!res)
        {
            return 0;
        }
        if(! (byte_size > (device->bloc_size - a_byte_offset)))
        {
            // no more to read, return now
            return byte_size;
        }
        read_byte += (device->bloc_size - a_byte_offset);
        a_buffer += (device->bloc_size - a_byte_offset);
        ++ a_block_offset;
    }

    int i;

    for(i=0; i<a_block_number; ++i)
    {
        mutex_lock(a_device->mutex);
        res=fdc_rw( a_block_offset,
                    a_buffer,
                    read,
                    0,
                    device->bloc_size,
                    p,
                    a_device);
        mutex_unlock(a_device->mutex);
        if (!res)
        {
            return read_byte;
        }
        read_byte += device->bloc_size;
        a_buffer += device->bloc_size;
        ++ a_block_offset;
    }

    if(a_last_byte_size!=0)
    {
        mutex_lock(a_device->mutex);
        res=fdc_rw( a_block_offset,
                    a_buffer,
                    read,
                    0,
                    a_last_byte_size,
                    p,
                    a_device);
        mutex_unlock(a_device->mutex);
        if (!res)
        {
            return read_byte;
        }
        read_byte += a_last_byte_size;
    }
    return read_byte;
}


static ssize_t floppy_read_block(struct block_dev* device, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return floppy_access_block(device,dest,buffer,block_offset,byte_offset,byte_size,1);
}

static ssize_t floppy_write_block(struct block_dev* device, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return floppy_access_block(device,from,(void*) buffer,block_offset,byte_offset,byte_size,0);
}

int floppy_close(struct fichier * fich)
{
    return 0;
}

static int floppy_devfs_open_block(struct fichier * fich, int type, struct block_dev * device)
{
    int i = 0;

    fich->data = device;

    fich->pos = 0;
    fich->read = floppy_read;
    fich->close = floppy_close;
    fich->write = floppy_write;
    fich->ioctl = NULL;

    return i;
}


/*
 * since reads and writes differ only by a few lines, this handles both.  This
 * function is called by read_block() and write_block()
 */
int fdc_rw( int block,
            char *blockbuff,
            int read,
            int offset,
            int size,
            struct process * p,
            struct floppydev * device)
{
    int head,track,sector,tries;
    unsigned long flags;
    int kernel;

#if 0
    printk("fdc_rw(): PID %d, %s: block %d, offset %d, size %d\n",
        p->pid, (read == 0) ? "write" : "read", block, offset, size);
#endif

    /* convert logical address into physical address */
    block2hts(block,&head,&track,&sector);
    //   printf("block %d = %d:%02d:%02d\n",block,head,track,sector);

    if (!read && blockbuff)
    {
        kernel = (p == NULL || p->kernel != 0);
        if (kernel == 0)
            set_cr3(mm_get_phys_cr3(p->space));

        /* copy data from data buffer into track buffer
         * This is write mode*/
        memcpy((void*)(tbaddr+offset),blockbuff,size);

        if (kernel == 0)
            get_system_cr3();

    }

    for (tries = 0;tries < 3;tries++) {
        /* check for diskchange */
        if (inb(FDC_DIR) & 0x80) {
            dchange = 1;
            seek(1,device);  /* clear "disk change" status */
            recalibrate(device);
            motoroff();
            return 0;
        }

        /* move head to right track */
        if (!seek(track,device)) {
            motoroff();
            printk("fdc_rw(): warning: track seek failed\n");
            return 0;
        }

        /* program data rate (500K/s) */
        outb_p(0,FDC_CCR);

        /* spin up the disk */
        motoron();

        flags = irq_disable();
        done = 0;
        device->to_wake=current;
        /* send command */
        if (read) {
            dma_xfer(2,tbaddr,512,0);
            sendbyte(CMD_READ);
        } else {
            dma_xfer(2,tbaddr,512,1);
            sendbyte(CMD_WRITE);
        }

        sendbyte(head << 2);
        sendbyte(track);
        sendbyte(head);
        sendbyte(sector);
        sendbyte(2);               /* 512 bytes/sector */
        sendbyte(geometry.spt);
        if (geometry.spt == DG144_SPT)
            sendbyte(DG144_GAP3RW);  /* gap 3 size for 1.44M read/write */
        else
            sendbyte(DG168_GAP3RW);  /* gap 3 size for 1.68M read/write */
        sendbyte(0xff);            /* DTL = unused */

        irq_restore(flags);

        /* wait for command completion */
        /* read/write don't need "sense interrupt status" */
        waitfdc(0);

        /* Stop the motor */
        motoroff();

        if ((status[0] & 0xc0) == 0) break;   /* worked! outta here! */

        recalibrate(device);  /* oops, try again... */
    }

    if (read && blockbuff)
    {
        kernel = (p == NULL || p->kernel != 0);
        if (kernel == 0)
            set_cr3(mm_get_phys_cr3(p->space));

        /* copy data from track buffer into data buffer
         * This is read mode */
        memcpy(blockbuff,(void*)(tbaddr+offset),size);

        if (kernel == 0)
            get_system_cr3();
    }

    /*   printk("status bytes: ");
         for (i = 0;i < statsz;i++)
         printk("%02x ",status[i]);

         printk("\n");*/

    if (tries != 3) {
        return 1;
    }
    else {
        printk("fdc_rw(): warning: track seek failed\n");
        return 0;
    }
}


/* this formats a track, given a certain geometry */
int format_track(unsigned char track,DrvGeom *g,struct floppydev * device)
{
    int i,h,r,r_id,split;
    char tmpbuff[256];
    unsigned long flags;

    device->to_wake=current;

    /* check geometry */
    if (g->spt != DG144_SPT && g->spt != DG168_SPT)
        return 0;

    /* spin up the disk */
    motoron();

    /* program data rate (500K/s) */
    outb_p(0,FDC_CCR);

    seek(track,device);  /* seek to track */

    /* precalc some constants for interleave calculation */
    split = g->spt / 2;
    if (g->spt & 1) split++;

    for (h = 0;h < g->heads;h++) {
        /* for each head... */

        /* check for diskchange */
        if (inb(FDC_DIR) & 0x80) {
            dchange = 1;
            seek(1,device);  /* clear "disk change" status */
            recalibrate(device);
            motoroff();
            return 0;
        }

        i = 0;   /* reset buffer index */
        for (r = 0;r < g->spt;r++) {
            /* for each sector... */

            /* calculate 1:2 interleave (seems optimal in my system) */
            r_id = r / 2 + 1;
            if (r & 1) r_id += split;

            /* add some head skew (2 sectors should be enough) */
            if (h & 1) {
                r_id -= 2;
                if (r_id < 1) r_id += g->spt;
            }

            /* add some track skew (1/2 a revolution) */
            if (track & 1) {
                r_id -= g->spt / 2;
                if (r_id < 1) r_id += g->spt;
            }

            /**** interleave now calculated - sector ID is stored in r_id ****/

            /* fill in sector ID's */
            tmpbuff[i++] = track;
            tmpbuff[i++] = h;
            tmpbuff[i++] = r_id;
            tmpbuff[i++] = 2;
        }

        /* copy sector ID's to track buffer */
        memcpy((void*)tbaddr,tmpbuff,i);

        flags = irq_disable();
        done = 0;
        device->to_wake=current;
        /* start dma xfer */
        dma_xfer(2,tbaddr,i,1);

        /* prepare "format track" command */
        sendbyte(CMD_FORMAT);
        sendbyte(h << 2);
        sendbyte(2);
        sendbyte(g->spt);
        if (g->spt == DG144_SPT)
            sendbyte(DG144_GAP3FMT);    /* gap3 size for 1.44M format */
        else
            sendbyte(DG168_GAP3FMT);    /* gap3 size for 1.68M format */
        sendbyte(0);     /* filler byte */

        irq_restore(flags);

        /* wait for command to finish */
        if (!waitfdc(0))
            return 0;

        if (status[0] & 0xc0) {
            motoroff();
            return 0;
        }
    }

    motoroff();

    return 1;
}
/* definition of DMA channels */
const static DmaChannel dmainfo[] = {
    { 0x87, 0x00, 0x01 },
    { 0x83, 0x02, 0x03 },
    { 0x81, 0x04, 0x05 },
    { 0x82, 0x06, 0x07 }
};

/*
 * this allocates a buffer in the < 1M range, maps it and returns the linear
 * address, also setting the physical in the integer pointed at
 */

//char _dma_buffer[512];

long alloc_dma_buffer(int size)
{

    //printk("dma_buffer : %x\n",_dma_buffer);
    //return((long)_dma_buffer);
    return 0xFE00;

}

/*
 * this sets up a DMA trasfer between a device and memory.  Pass the DMA
 * channel number (0..3), the physical address of the buffer and transfer
 * length.  If 'read' is 1, then transfer will be from memory to device,
 * else from the device to memory.
 */
void dma_xfer(int channel,long physaddr,int length,int read)
{
    long page,offset;

    if(channel > 3) return;

    /* calculate dma page and offset */
    page = physaddr >> 16;
    offset = physaddr & 0xffff;
    length -= 1;  /* with dma, if you want k bytes, you ask for k - 1 */

    //   __asm__("cli");  /* disable irq's */

    /* set the mask bit for the channel */
    outb_p(channel | 4,0x0a);

    /* clear flipflop */
    outb_p(0,0x0c);

    /* set DMA mode (write+single+r/w) */
    outb_p((read ? 0x48 : 0x44) + channel,0x0b);

    /* set DMA page */
    outb_p(page,dmainfo[channel].page);

    /* set DMA offset */
    outb_p(offset & 0xff,dmainfo[channel].offset);  /* low byte */
    outb_p(offset >> 8,dmainfo[channel].offset);    /* high byte */

    /* set DMA length */
    outb_p(length & 0xff,dmainfo[channel].length);  /* low byte */
    outb_p(length >> 8,dmainfo[channel].length);    /* high byte */

    /* clear DMA mask bit */
    outb_p(channel,0x0a);

    //   __asm__("sti");  /* enable irq's */
}

/* ensure all mem is locked */
//int _crt0_startup_flags = _CRT0_FLAG_LOCK_MEMORY;

/* test functions */

int format_floppy(struct floppydev * device)
{
    int i;
    DrvGeom geometry;
    log_disk(&geometry,device);
    for (i = 0;i < geometry.tracks;i++) {
        if (!format_track(i,&geometry,device)) {
            if (diskchange())
                printk("diskchange - abort!\n");
            else
                printk("\nerror!\n");
            return 1;
        }
        printk("formatted track %d\n",i);
    }
    return 0;
}

#if 0
// this is used by the old fat12 driver
// I will remove it when the new vfat driver works
int read_floppy(char * buff,int sector,int nb)
{
    int i;
    //DrvGeom geometry;
    for(i=0;i<nb;i++) read_block(sector+i,(char*) buff+512*i,&device1);
    motoroff();
    outb_p(0x0c,FDC_DOR);  /* turn off floppy motor */
    motor = 0;
    return nb;

}

int write_floppy(char * buff,int sector,int nb)
{
    int i;
    //DrvGeom geometry;
    for(i=0;i<nb;i++) write_block(sector+i,(char*) buff+512*i,&device1);
    motoroff();
    outb_p(0x0c,FDC_DOR);  /* turn off floppy motor */
    motor = 0;
    return nb;
}
#endif

static struct block_dev * get_floppy_device(const char * param,struct block_driver * device)
{
    // TODO implement this better
    return &floppy_device_1;
}


struct block_driver floppy_driver __driver_block =
{
    .name="floppy",
    .init=init_floppy,
    .close=0,
    .get_device=get_floppy_device,
    .next=0
};

