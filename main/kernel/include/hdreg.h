#ifndef ___IDE_H__
#define ___IDE_H__


/* Registers */
#define ATA_DATA                        0x00    /* (R/W) Data register */

#define ATA_ERROR                       0x01    /* (R) error register */

#define ATA_PRECOMP                     0x01    /* (W) precompensation */

#define ATA_SECTOR_COUNT                0x02    /* (W) sector count register */

#define ATA_SECTOR_NUMBER               0x03    /* (W) sector number register */

#define ATA_CYL_LSB                     0x04    /* (W) cylinder# LSB */

#define ATA_CYL_MSB                     0x05    /* (W) cylinder# MSB */

#define ATA_DRIVE                       0x06    /* (W) drive/head/lba */
#define         ATA_D_IBM               0xa0    /* bits that must be set */
#define         ATA_D_LBA               0x40    /* use LBA ? */
#define         ATA_D_MASTER            0x00    /* select master */
#define         ATA_D_SLAVE             0x10    /* select slave */


#define ATA_STATUS                      0x07    /* (R) status register */
#define         ATA_S_ERROR             0x01    /* error */
#define         ATA_S_INDEX             0x02    /* index */
#define         ATA_S_CORR              0x04    /* data corrected */
#define         ATA_S_DRQ               0x08    /* data request */
#define         ATA_S_DSC               0x10    /* drive Seek Completed */
#define         ATA_S_DWF               0x20    /* drive write fault */
#define         ATA_S_DRDY              0x40    /* drive ready */
#define         ATA_S_BSY               0x80    /* busy */

#define ATA_CMD                         0x07    /* (W) command register */
#define         ATA_C_ATA_IDENTIFY      0xec    /* get ATA params */
#define         ATA_C_ATAPI_IDENTIFY    0xa1    /* get ATAPI params*/
#define         ATA_C_READ              0x20    /* read command */
#define         ATA_C_WRITE             0x30    /* write command */
#define         ATA_C_READ_MULTI        0xc4    /* read multi command */
#define         ATA_C_WRITE_MULTI       0xc5    /* write multi command */
#define         ATA_C_SET_MULTI         0xc6    /* set multi size command */
#define         ATA_C_PACKET_CMD        0xa0    /* set multi size command */

#define ATA_ALTPORT                     0x206   /* (R) alternate
                                                   Status register */

#define ATA_DEVICE_CONTROL              0x206   /* (W) device control
                                                   register */
#define         ATA_A_nIEN              0x02    /* disable interrupts */
#define         ATA_A_RESET             0x04    /* RESET controller */
#define         ATA_A_4BIT              0x08    /* 4 head bits */

/* Magic numbers used to detect ATAPI devices */
#define ATAPI_MAGIC_LSB                 0x14
#define ATAPI_MAGIC_MSB                 0xeb

/* This structure describe the informations returned by the Identify
   Device command (imposed by the ATA standard) */
typedef struct ide_device_info
{
  unsigned short general_config_info;      /* 0 */
  unsigned short nb_logical_cylinders;     /* 1 */
  unsigned short reserved1;                /* 2 */
  unsigned short nb_logical_heads;         /* 3 */
  unsigned short unformatted_bytes_track;  /* 4 */
  unsigned short unformatted_bytes_sector; /* 5 */
  unsigned short nb_logical_sectors;       /* 6 */
  unsigned short vendor1[3];               /* 7-9 */
  unsigned char  serial_number[20];        /* 10-19 */
  unsigned short buffer_type;              /* 20 */
  unsigned short buffer_size;              /* 21 */
  unsigned short ecc_bytes;                /* 22 */
  unsigned char  firmware_revision[8];     /* 23-26 */
  unsigned char  model_number[40];         /* 27-46 */
  unsigned char  max_multisect;            /* 47 */
  unsigned char  vendor2;
  unsigned short dword_io;                 /* 48 */
  unsigned char  vendor3;                  /* 49 */
  unsigned char  capabilities;
  unsigned short reserved2;                /* 50 */
  unsigned char  vendor4;                  /* 51 */
  unsigned char  pio_trans_mode;
  unsigned char  vendor5;                  /* 52 */
  unsigned char  dma_trans_mode;
  unsigned short fields_valid;             /* 53 */
  unsigned short cur_logical_cylinders;    /* 54 */
  unsigned short cur_logical_heads;        /* 55 */
  unsigned short cur_logical_sectors;      /* 56 */
  unsigned short capacity1;                /* 57 */
  unsigned short capacity0;                /* 58 */
  unsigned char  multsect;                 /* 59 */
  unsigned char  multsect_valid;
  unsigned int lba_capacity;             /* 60-61 */
  unsigned short dma_1word;                /* 62 */
  unsigned short dma_multiword;            /* 63 */
  unsigned short pio_modes;                /* 64 */
  unsigned short min_mword_dma;            /* 65 */
  unsigned short recommended_mword_dma;    /* 66 */
  unsigned short min_pio_cycle_time;       /* 67 */
  unsigned short min_pio_cycle_time_iordy; /* 68 */
  unsigned short reserved3[11];            /* 69-79 */
  unsigned short major_version;            /* 80 */
  unsigned short minor_version;            /* 81 */
  unsigned short command_sets1;            /* 82 */
  unsigned short command_sets2;            /* 83 dixit lk : b14 (smart enabled) */
  unsigned short reserved4[4];             /* 84-87 */
  unsigned short dma_ultra;                /* 88 dixit lk */
  unsigned short reserved5[37];            /* 89-125 */
  unsigned short last_lun;                 /* 126 */
  unsigned short reserved6;                /* 127 */
  unsigned short security;                 /* 128 */
  unsigned short reserved7[127];
} __attribute__((packed)) ide_device_info_t;


#define IDE_MAX_CTRL             2
#define IDE_MAX_DEV_PER_CTRL     2
#define IDE_PRIMARY_CONTROLLER   0
#define IDE_SECONDARY_CONTROLLER 1

#define IDE_MASTER 0
#define IDE_SLAVE  1
#define IDE_READ   0
#define IDE_WRITE  1

typedef enum { IDE_DEV_NOT_PRESENT=0x42, 
	       IDE_DEV_ATA, IDE_DEV_ATAPI } ide_device_type_t;

typedef struct dsk_part
{
	unsigned char boot;
	unsigned char tete_debut;
	unsigned char sect_debut;
	unsigned char cyl_debut;
	unsigned char type;
	unsigned char tete_fin;
	unsigned char sect_fin;
	unsigned char cyl_fin;
	unsigned long sect_sb;
	unsigned long taille;
} __attribute__((packed)) dsk_part_t;


struct ide_controller;
typedef struct ide_device
{
  unsigned int id;

  ide_device_type_t type;

  unsigned short cylinder_nb;
  unsigned short head_nb;
  unsigned short sector_per_track;
  int  block_count;
  int   blk_size;

  char model_name[41];
  dsk_part_t part[4];
  struct ide_controller *ctrl;
#define HARDDISK_LBA_CAPABLE 0x1
  int flags;

} ide_device_t; 

typedef struct ide_controller
{
  unsigned int id;
  unsigned short ioaddr;
  unsigned short irq;

  enum { IDE_CTRL_NOT_PRESENT, IDE_CTRL_READY } state;

  struct ide_device devices[IDE_MAX_DEV_PER_CTRL];
} ide_controller_t;

/* _ide.c */

/** 
 * Initialize IDE controllers and devices
 *
 * @return 0 or error code
 */
int init_hd(void);

/**
 * Perform an I/O operation in polled mode. 
 *
 * @param dev The device
 *
 * @param op_type Type of operation to be performed (IDE_READ or IDE_WRITE)
 *
 * @param sector_num The sector number at which the operation starts
 *
 * @param buffer The buffer to be used for the operation (as input or output)
 *
 * @param len Length of the operation (must be equal to block size)
 *
 * @todo Use IRQ
 * @todo Implement multiple sector operations
 *
 * @result 0 or error code
 */
int _ide_io_polled_operation(ide_device_t *dev, int op_type, 
				  int block_start, unsigned short *buffer, struct process * owner);

/* _ide_karm.c */
int _ide_register_disk(char *name, ide_device_t *device);




#endif /* ___IDE_H__ */



