/* $Id: floppy.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef _FLOPPY_H_
#define _FLOPPY_H_

#include<mutex.h>

/* datatypes */
/* hardware datatypes */
typedef unsigned char BYTE;           /* 8-bit byte */
typedef unsigned short WORD;          /* 16-bit word */
typedef unsigned long DWORD;          /* 32-bit dword */
typedef unsigned long ADDR;           /* address that should not be deref'd */

/* integer types */
typedef unsigned char UINT8;          /* 8-bit unsigned integer */
typedef signed char INT8;             /* 8-bit signed integer */
typedef unsigned short UINT16;        /* 16-bit unsigned integer */
typedef signed short INT16;           /* 16-bit signed integer */
typedef unsigned long UINT32;         /* 32-bit unsigned integer */
typedef signed long INT32;            /* 32-bit signed integer */ 
 
/* logical datatypes */
typedef unsigned char CHAR;           /* ISO 8859-1 character */
typedef unsigned char *STRPTR;        /* C-style NUL-terminated string */
typedef enum { FALSE=0,TRUE=1 } BOOL; /* boolean value */

/* constants */
#ifndef NULL
#define NULL ((void *)0)
#endif /* NULL */

/* useful macros */
#define BITFIELD(name,width) unsigned int name : width
#define HIBYTE(x) ((BYTE)((x) >> 8))
#define LOBYTE(x) ((BYTE)((x) & 0xff))
#define ABS(x) ((x) < 0 ? -(x) : (x))    /* NB: multiple evaluations! */

/* drive geometry */
typedef struct DrvGeom {
   BYTE heads;
   BYTE tracks;
   BYTE spt;     /* sectors per track */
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
BOOL diskchange(void);
void motoron(void);
void motoroff(void);
void recalibrate(struct floppydev * device);
BOOL seek(int track,struct floppydev * device);
BOOL log_disk(DrvGeom *g,struct floppydev * device);
BOOL read_block(int block,BYTE *blockbuff,struct floppydev * device);
BOOL write_block(int block,BYTE *blockbuff,struct floppydev * device);
BOOL format_track(BYTE track,DrvGeom *g,struct floppydev * device);

/*
typedef struct IrqSave {
   _go32_dpmi_seginfo oldhdlr;
   _go32_dpmi_seginfo newhdlr;
} IrqSave;*/

/* used to store hardware definition of DMA channels */
typedef struct DmaChannel {
   BYTE page;     /* page register */
   BYTE offset;   /* offset register */
   BYTE length;   /* length register */
} DmaChannel;

/* function prototypes */
//void set_irq_handler(int irq,void (*handler)(void),IrqSave *irqsave);
long alloc_dma_buffer(int size);
void dma_xfer(int channel,long physaddr,int length,BOOL read);

struct disquette
{
    int ordre;   // 0 mount, 1 open, 2 read, 3 write, 4 close ,5 exec
    struct process * p;     // process a réveiller
    char * buf; // buffer du read/write, dans le process
    int fd; // numero du fichier
    int used; // a 1 si utilisation en cours
    int retour;
    int nb; //taille a lire
  int param;
};
extern int pid_gestion_disque;
extern struct disquette disque_a;

#endif /* _FLOPPY_H_ */
