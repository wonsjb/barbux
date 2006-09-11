/* $Id: floppy.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


#ifndef _FLOPPY_H_
#define _FLOPPY_H_

#include<mutex.h>


/* drive geometry */
typedef struct DrvGeom {
   unsigned char heads;
   unsigned char tracks;
   unsigned char spt;     /* sectors per track */
} DrvGeom;

/* drive geometries */
#define DG144_HEADS       2     /* heads per drive (1.44M) */
#define DG144_TRACKS     80     /* number of tracks (1.44M) */
#define DG144_SPT        18     /* sectors per track (1.44M) */
#define DG144_GAP3FMT  0x54     /* gap3 while formatting (1.44M) */
#define DG144_GAP3RW   0x1b     /* gap3 while reading/writing (1.44M) */

#define DG168_HEADS       2     /* heads per drive (1.68M) */
#define DG168_TRACKS     80     /* number of tracks (1.68M) */
#define DG168_SPT        21     /* sectors per track (1.68M) */
#define DG168_GAP3FMT  0x0c     /* gap3 while formatting (1.68M) */
#define DG168_GAP3RW   0x1c     /* gap3 while reading/writing (1.68M) */

/* IO ports */
#define FDC_DOR  (0x3f2)   /* Digital Output Register */
#define FDC_MSR  (0x3f4)   /* Main Status Register (input) */
#define FDC_DRS  (0x3f4)   /* Data Rate Select Register (output) */
#define FDC_DATA (0x3f5)   /* Data Register */
#define FDC_DIR  (0x3f7)   /* Digital Input Register (input) */
#define FDC_CCR  (0x3f7)   /* Configuration Control Register (output) */

/* command bytes (these are 765 commands + options such as MFM, etc) */
#define CMD_SPECIFY (0x03)  /* specify drive timings */
#define CMD_WRITE   (0xc5)  /* write data (+ MT,MFM) */
#define CMD_READ    (0xe6)  /* read data (+ MT,MFM,SK) */
#define CMD_RECAL   (0x07)  /* recalibrate */
#define CMD_SENSEI  (0x08)  /* sense interrupt status */
#define CMD_FORMAT  (0x4d)  /* format track (+ MFM) */
#define CMD_SEEK    (0x0f)  /* seek track */
#define CMD_VERSION (0x10)  /* FDC version */


/* function prototypes */

struct floppydev
{
    mutex_t mutex;
    struct process * to_wake;
};


void deinit(void);

void reset(struct floppydev * device);
int diskchange(void);
void motoron(void);
void motoroff(void);
void recalibrate(struct floppydev * device);
int seek(int track,struct floppydev * device);
int log_disk(DrvGeom *g,struct floppydev * device);
int read_block(int block,char *blockbuff,struct floppydev * device);
int write_block(int block,char *blockbuff,struct floppydev * device);
int format_track(unsigned char track,DrvGeom *g,struct floppydev * device);

/* used to store hardware definition of DMA channels */
typedef struct DmaChannel {
   unsigned char page;     /* page register */
   unsigned char offset;   /* offset register */
   unsigned char length;   /* length register */
} DmaChannel;

/* function prototypes */
//void set_irq_handler(int irq,void (*handler)(void),IrqSave *irqsave);
long alloc_dma_buffer(int size);
void dma_xfer(int channel,long physaddr,int length,int read);

#endif /* _FLOPPY_H_ */
