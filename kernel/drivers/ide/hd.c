/* $Id: hd.c,v 1.6 2006/11/11 16:50:43 rmp91 Exp $ */

/*
 * Copyright (C) 2000, Thomas Petazzoni <thomas.petazzoni@enix.org>
 * http://kos.enix.org
 *
 * ATA driver
 * with the help of Soren Schmidt, <sos@freebsd.dk>
 */

#include <process.h>
#include <hdreg.h>
#include <io.h>
#include <stdio.h>
#include <erreur.h>
#include <mutex.h>
#include <devfs.h>
#include <kalloc.h>
#include <barbux.h>
#include <bstdarg.h>
#include <vsprintf.h>
#include <block.h>
#include <string.h>
#include <features.h>


// Used to parse the first block (were is the partition table)
typedef struct secteur_0 
{
    unsigned char mbr[0x1be];
    dsk_part_t part1;
    dsk_part_t part2;
    dsk_part_t part3;
    dsk_part_t part4;
    unsigned char magic[2];
} __attribute__((packed)) secteur_0_t;

/*secteur_0_t * sec_0;
  dsk_part_t * partitions;
  secteur_0_t ** sec_0_part;
  */

struct ide_part_device
{
    ide_device_t * device_ide;
    dsk_part_t partition_info;
};

static int register_devices(struct block_driver * driver);

static struct block_dev * list_of_devices;

void do_hd()
{
    //rien
}


static int _ide_io_polled_operation(ide_device_t *dev, int op_type,
                                    int block_start, int offset, int size, unsigned char* buffer, struct process *owner);


/**
 * Description of all IDE controllers and their devices.
 */
static ide_controller_t controllers[IDE_MAX_CTRL] =
{
    { .id      = IDE_PRIMARY_CONTROLLER, 
        .ioaddr  = 0x1F0, 
        .irq     = 14, 
        .state   = IDE_CTRL_NOT_PRESENT, 
        .devices = {
            [IDE_MASTER] = { 
                .id = IDE_MASTER,
                .type = IDE_DEV_NOT_PRESENT,
                .ctrl = & controllers[IDE_PRIMARY_CONTROLLER]
            },
            [IDE_SLAVE] = { 
                .id = IDE_SLAVE,
                .type = IDE_DEV_NOT_PRESENT,
                .ctrl = & controllers[IDE_PRIMARY_CONTROLLER]
            }
        }
    },
    { .id      = IDE_SECONDARY_CONTROLLER, 
        .ioaddr  = 0x170, 
        .irq     = 15, 
        .state   = IDE_CTRL_NOT_PRESENT, 
        .devices = {
            [IDE_MASTER] = { 
                .id = IDE_MASTER,
                .type = IDE_DEV_NOT_PRESENT,
                .ctrl = & controllers[IDE_SECONDARY_CONTROLLER]
            },
            [IDE_SLAVE] = { 
                .id = IDE_SLAVE,
                .type = IDE_DEV_NOT_PRESENT,
                .ctrl = & controllers[IDE_SECONDARY_CONTROLLER]
            }
        }
    }
};

/**
 * Initialize a controller :
 *  -# Make sure controller is present
 *  -# See which devices are present on the controller
 *
 * @param ctrl The controller to initialize
 *
 * @result 0 on success, error code on failure
 */ 
static int _ide_init_controller(ide_controller_t *ctrl)
{
    int status0, status1;
    int mask = 0;
    int timeout;

    /* Get status of controllers */
    outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
    udelay(1);
    status0 = inb(ctrl->ioaddr + ATA_STATUS);

    outb(ATA_D_IBM | ATA_D_SLAVE, ctrl->ioaddr + ATA_DRIVE);
    udelay(1);
    status1 = inb(ctrl->ioaddr + ATA_STATUS);

    if((status0 & 0xf8) != 0xf8)
        mask |= 0x01;
    if((status1 & 0xf8) != 0xf8)
        mask |= 0x02;

    /* If both BSY bit are set => leave */
    if((status0 & ATA_S_BSY) && (status1 & ATA_S_BSY))
        return 0;

    /* no device present */
    if(!mask)
        return 0;

    /* select the master */
    outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
    udelay(1000);

    //  go_to_sleep(1);
    /* send reset */
    outb(ATA_A_nIEN | ATA_A_RESET, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    udelay(1);
    outb(ATA_A_nIEN, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    udelay(1);
    inb(ctrl->ioaddr + ATA_ERROR);
    outb(ATA_A_4BIT, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    udelay(1);

    /* wait busy */
    for(timeout = 0; timeout < 300000; timeout++)
    {
        /* select master and get status register */
        outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
        udelay(1);
        status0 = inb(ctrl->ioaddr + ATA_STATUS);

        /* select slave and get status register */
        outb(ATA_D_IBM | ATA_D_SLAVE, ctrl->ioaddr + ATA_DRIVE);
        udelay(1);
        status1 = inb(ctrl->ioaddr + ATA_STATUS);

        if(mask == 0x01)
            if(!(status0 & ATA_S_BSY))
                break;
        if(mask == 0x02)
            if(!(status1 & ATA_S_BSY))
                break;
        if(mask == 0x03)
            if(!(status0 & ATA_S_BSY) && !(status1 & ATA_S_BSY))
                break;
        udelay(1);
    }

    if(status0 & ATA_S_BSY)
        mask &= ~0x01;
    if(status1 & ATA_S_BSY)
        mask &= ~0x02;

    /* no device */
    if(!mask)
        return 0;

    /* there's at least one device, initialize state */
    ctrl->state = IDE_CTRL_READY;

    /* Detect devices on the master */
    outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
    udelay(1);

    /* ATAPI cdrom ? */
    if(inb(ctrl->ioaddr + ATA_CYL_LSB) == ATAPI_MAGIC_LSB &&
       inb(ctrl->ioaddr + ATA_CYL_MSB) == ATAPI_MAGIC_MSB)
    {
        ctrl->devices[IDE_MASTER].type = IDE_DEV_ATAPI;
    }

    /* Detect devices on the slave */
    outb(ATA_D_IBM | ATA_D_SLAVE, ctrl->ioaddr + ATA_DRIVE);
    udelay(1);

    /* ATAPI cdrom ? */
    if(inb(ctrl->ioaddr + ATA_CYL_LSB) == ATAPI_MAGIC_LSB &&
       inb(ctrl->ioaddr + ATA_CYL_MSB) == ATAPI_MAGIC_MSB)
    {
        ctrl->devices[IDE_SLAVE].type = IDE_DEV_ATAPI;
    }

    /* Wasn't an ATAPI device on master, but there is a device -> hard
       disk */
    if((status0 != 0x00) && 
       (ctrl->devices[IDE_MASTER].type == IDE_DEV_NOT_PRESENT))
    {
        outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
        //      go_to_sleep(1);
        udelay(1000);
        outb(0x58, ctrl->ioaddr + ATA_ERROR);
        outb(0xa5, ctrl->ioaddr + ATA_CYL_LSB);
        if(inb(ctrl->ioaddr + ATA_ERROR) != 0x58 &&
           inb(ctrl->ioaddr + ATA_CYL_LSB) == 0xa5)
        {
            ctrl->devices[IDE_SLAVE].type = IDE_DEV_ATA;
        }
    }

    /* Wasn't an ATAPI device on slave, but there is a device -> hard
       disk */  
    if((status1 != 0x00) && 
       (ctrl->devices[IDE_SLAVE].type == IDE_DEV_NOT_PRESENT))
    {
        outb(ATA_D_IBM | ATA_D_SLAVE, ctrl->ioaddr + ATA_DRIVE);
        //      go_to_sleep(1);
        udelay(1000);
        outb(0x58, ctrl->ioaddr + ATA_ERROR);
        outb(0xa5, ctrl->ioaddr + ATA_CYL_LSB);
        if(inb(ctrl->ioaddr + ATA_ERROR) != 0x58 &&
           inb(ctrl->ioaddr + ATA_CYL_LSB) == 0xa5)
        {
            ctrl->devices[IDE_SLAVE].type = IDE_DEV_ATA;
        }
    }

    return 0;
}

/**
 * Convert an IDE string (as returned by the controller) to a regular
 * ASCII string.
 *
 * @param dst The address where to store the resulting ASCII string
 *
 * @param src The source IDE string
 *
 * @param len The length of the conversion (destination string must be
 *            long enough)
 */
static void _ide_convert_to_ascii(char *dst, unsigned char *src, int len)
{
    int i;

    for(i = 0; i < len; i=i+2)
    {
        dst[i] = (src[i+1] & 0xff);
        dst[i+1] = (src[i] & 0xff);
    }

    dst[len] = '\0';
    for(i = len; i > 0; i--)
    {
        if(dst[i] == 0)
            continue;
        else if(dst[i] == ' ')
            dst[i] = '\0';
        else
            break;
    }
}

/** 
 * Get device informations for ATA devices. This function sends the
 * "Identify drive" command, and wait for the result in polled mode.
 *
 * @param dev The device for which we want to get informations
 *
 * @result 0 or error code
 */
static int _ide_get_device_info(ide_device_t *dev)
{ 
    int timeout, status=0;
    unsigned short buffer[256];
    int ioaddr = dev->ctrl->ioaddr;
    ide_device_info_t *dinfo;
    int i;

    /* Disable interrupts, set device, and send IDENTIFY command */
    outb(ATA_A_nIEN | ATA_A_4BIT, ioaddr + ATA_DEVICE_CONTROL);
    udelay(1);
    outb(ATA_D_IBM | ((dev->id == IDE_MASTER) ? ATA_D_MASTER : ATA_D_SLAVE), 
         ioaddr + ATA_DRIVE);
    outb(ATA_C_ATA_IDENTIFY, ioaddr + ATA_CMD);

    /* Wait for command completion */
    for(timeout = 0; timeout < 30000; timeout++)
    {
        status = inb(ioaddr + ATA_STATUS);
        if(!(status & ATA_S_BSY))
            break;

        udelay(1);
    }

    /* Check for DRQ to be set */
    if(!(status & ATA_S_DRQ))
    {
        printk("[get_drv_infos] DRQ wasn't set after IDENTIFY\n");
        return -1;
    }
    /* Read data */
    for(i = 0; i < 256; i++)
    {
        buffer[i] = inw(ioaddr);
    }


    dinfo = (ide_device_info_t *) buffer;

    dev->cylinder_nb      = dinfo->nb_logical_cylinders;
    dev->head_nb          = dinfo->nb_logical_heads;
    dev->sector_per_track = dinfo->nb_logical_sectors;
    dev->blk_size         = 512;

    if(dev->sector_per_track == 0 || dev->head_nb == 0 ||
       dev->cylinder_nb == 0)
    {
        return -ENOENT;
    }

    dev->flags = 0;

    /* Does this device really support LBA */
    if(dinfo->capabilities & (1<<1)     /* LBA bit must be set */
       && dinfo->major_version          /* major version must be non 0 */
       && (dinfo->fields_valid & 1)     /* lba fields must be valid */
       && (dinfo->lba_capacity))        /* lba capacity must be non 0 */
        dev->flags |= HARDDISK_LBA_CAPABLE;

    /* Find real capacity */
    if(dev->head_nb == 16 &&
       dev->sector_per_track == 63 &&
       dev->cylinder_nb == 16383)
    {
        if(dev->flags & HARDDISK_LBA_CAPABLE)
            dev->block_count = dinfo->lba_capacity;
        else
            printk("Large hd without LBA ...\n");
    }
    else
        dev->block_count = 
            dev->cylinder_nb * 
            dev->sector_per_track *
            dev->head_nb;

    /* Convert different strings */
    _ide_convert_to_ascii(dev->model_name, dinfo->model_number, 40);

    return 0;
}

/**
 * Register IDE devices
 *  -# Get device informations
 *
 * @param ctrl The controller in which the devices to be registered
 * are located
 *
 * @result 0 on success, an error code on failure
 */
static int _ide_init_devices(ide_controller_t *ctrl)
{
    unsigned int i;
    if(ctrl->state == IDE_CTRL_NOT_PRESENT)
        return 0;

    for (i = 0; i < IDE_MAX_DEV_PER_CTRL; i++)
    {
        char name[16];
        ide_device_t *dev;
        int result;

        dev = & ctrl->devices[i];

        if (dev->type == IDE_DEV_NOT_PRESENT)
        {
            printk("[ide] Device %d on ide%d not present\n", i, ctrl->id);
            continue;
        }
        else if (dev->type == IDE_DEV_ATA)
        {
            snprintf(name, sizeof(name), "ide%dhd%d", ctrl->id, i);


            result = _ide_get_device_info(dev);

            if (result < 0)
            {
                dev->type = IDE_DEV_NOT_PRESENT;
                continue;
            }

            printk("[ide] Detected Disk device %s, C/H/S=%d/%d/%d, size=%dMB\n",
                   name, dev->cylinder_nb, dev->head_nb,
                   dev->sector_per_track, dev->block_count >> 11);

        }
        else if (ctrl->devices[i].type == IDE_DEV_ATAPI)
        {
            snprintf(name, sizeof(name), "ide%dcd%d", ctrl->id, i);
            printk("[ide] Detected CDROM device %s\n", name);
        }
        mutex_init(&(dev->mutex),UNLOCKED);
    }

    return 0;
}


static int init_hd(struct block_driver * driver)
{
    unsigned int i;

    printk ("Init of IDE controler ...\n");


    for (i = 0; i < IDE_MAX_CTRL; i++)
    {
        ide_controller_t *ctrl;
        int result;

        ctrl = & controllers[i];
        result = _ide_init_controller(ctrl);
        if(result < 0)
        {
            return result;
        }
        //sec_0 = kalloc(IDE_MAX_CTRL * sizeof(secteur_0_t));
        //partitions = kalloc(IDE_MAX_CTRL * 4 * sizeof(dsk_part_t));
        //sec_0_part = kalloc(IDE_MAX_CTRL * 4 * sizeof(secteur_0_t *));

        result = _ide_init_devices(ctrl);
        if(result < 0)
        {
            return result;
        }
    }

    register_devices(driver);

    return 0;
}

static int close_hd(struct block_driver* driver)
{
    //TODO clean all the hd block devices
    return 0;
}

block_dev_t * get_device_hd(const char * param, struct block_driver* driver)
{
    // TODO implement this without using devfs
    return devfs_get_block(param);

}

int ide_open(int param, struct process * p,int type);
int part_open(int param, struct process * p,int type);

static int part_devfs_open(struct fichier * fich, int type, struct block_dev * device);
static ssize_t part_block_read(struct block_dev*, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
static ssize_t part_block_write(struct block_dev*, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
static int part_block_close(struct block_dev*);

static int ide_devfs_open(struct fichier * fich, int type, struct block_dev * device);
static ssize_t ide_block_read(struct block_dev*, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
static ssize_t ide_block_write(struct block_dev*, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
static int ide_block_close(struct block_dev*);


static void register_devices_internal_part(ide_device_t *dev, const char * name, struct block_driver * driver, dsk_part_t * part, int part_number, int blk_size, int bloc_size_bit)
{
    if(part->taille != 0)
    {
        struct block_dev * a_block_device_part = kalloc(sizeof(struct block_dev));

        // insersion on the head of list_of_devices
        a_block_device_part->next = list_of_devices;
        list_of_devices = a_block_device_part;

        struct ide_part_device * a_ide_part_device = kalloc(sizeof(struct ide_part_device));

        a_ide_part_device->device_ide=dev;
        memcpy(&(a_ide_part_device->partition_info),part,sizeof(dsk_part_t));

        a_block_device_part->devfs_open=part_devfs_open;
        a_block_device_part->read=part_block_read;
        a_block_device_part->write=part_block_write;
        a_block_device_part->close=part_block_close;
        a_block_device_part->size=part->taille;
        a_block_device_part->bloc_size=blk_size;
        a_block_device_part->bloc_size_bit=bloc_size_bit;
        a_block_device_part->driver=driver;
        a_block_device_part->data=(void*)a_ide_part_device;

        char aname[20];
        sprintf(aname,"%s%d",name,part_number);

        devfs_register_block(aname, a_block_device_part);
    }
}

static void register_devices_internal(ide_device_t *dev, const char * name, struct block_driver * driver)
{
    if(dev->type != IDE_DEV_NOT_PRESENT)
    {
        struct block_dev * a_block_device = kalloc(sizeof(struct block_dev));

        // insersion on the head of list_of_devices
        a_block_device->next = list_of_devices;
        list_of_devices = a_block_device;

        a_block_device->bloc_size_bit=-1;
        int a_blk_size = dev->blk_size;

        while(a_blk_size!=0)
        {
            (a_block_device->bloc_size_bit)++;
            a_blk_size = a_blk_size >> 1;
        }


        if(dev->type == IDE_DEV_ATA)
        {
            struct secteur_0 sec_0;
            memset(&sec_0,0,sizeof(struct secteur_0));
            _ide_io_polled_operation(dev, IDE_READ, 0,0,dev->blk_size,(unsigned char *) &sec_0,NULL);

            register_devices_internal_part(	dev, name, driver, &(sec_0.part1), 1, dev->blk_size, a_block_device->bloc_size_bit);
            register_devices_internal_part(	dev, name, driver, &(sec_0.part2), 2, dev->blk_size, a_block_device->bloc_size_bit);
            register_devices_internal_part(	dev, name, driver, &(sec_0.part3), 3, dev->blk_size, a_block_device->bloc_size_bit);
            register_devices_internal_part(	dev, name, driver, &(sec_0.part4), 4, dev->blk_size, a_block_device->bloc_size_bit);
        }
        a_block_device->devfs_open=ide_devfs_open;
        a_block_device->read=ide_block_read;
        a_block_device->write=ide_block_write;
        a_block_device->close=ide_block_close;
        a_block_device->size=dev->block_count;
        a_block_device->bloc_size=dev->blk_size;
        a_block_device->driver=driver;
        a_block_device->data=(void*)dev;

        devfs_register_block(name,a_block_device);
    }	
}

static int register_devices(struct block_driver * driver)
{
    register_devices_internal(&(controllers[0].devices[0]),"hda",driver);
    register_devices_internal(&(controllers[0].devices[1]),"hdb",driver);
    register_devices_internal(&(controllers[1].devices[0]),"hdc",driver);
    register_devices_internal(&(controllers[1].devices[1]),"hdd",driver);
    return 0;
} 




static int _ide_io_polled_operation(ide_device_t *dev, int op_type, 
                                    int block_start, int offset, int size, unsigned char* buffer, struct process *owner)
{
    int timeout, status = 0;
    int i;
    unsigned short cyl_lo, cyl_hi, sect, head;
    ide_controller_t *ctrl;
    unsigned short addr;


    ctrl = dev->ctrl;

    //printk("_ide_io_polled_operation : device : %x %d block_start = %d offset = %d size = %d\n",ctrl,(dev->flags & HARDDISK_LBA_CAPABLE),block_start,offset,size);

    if(op_type != IDE_READ && op_type != IDE_WRITE)
    {
        printk("type invalid\n");
        return -EINVAL;
    }

    if (ctrl->state == IDE_CTRL_NOT_PRESENT)
    {
        return -ENXIO;
    }

    if (ctrl->state != IDE_CTRL_READY)
    {
        return -EBUSY;
    }

    /* Does harddisk support LBA ? */
    if(dev->flags & HARDDISK_LBA_CAPABLE)
    {
        sect   = (block_start & 0xff);
        cyl_lo = (block_start >> 8) & 0xff;
        cyl_hi = (block_start >> 16) & 0xff;
        head   = ((block_start >> 24) & 0x0f) | 0x40;
    }
    else
    {
        int cylinder = block_start / 
            (dev->head_nb * dev->sector_per_track);
        int temp = block_start %
            (dev->head_nb * dev->sector_per_track);
        cyl_lo = cylinder & 0xff;
        cyl_hi = (cylinder >> 8) & 0xff;
        head   = temp / dev->sector_per_track;
        sect   = (temp % dev->sector_per_track) + 1;
    } 
    //printk("cyl_lo : %d cyl_hi %d head %d sect %d\n",cyl_lo,cyl_hi,head,sect);
    /* I don't know if we really need this, but without this, the Error
       bit of the status register is set, even before sending the
       command ! */
    outb(ATA_D_IBM | ATA_D_MASTER, ctrl->ioaddr + ATA_DRIVE);
    udelay(100);
    outb(ATA_A_nIEN | ATA_A_RESET, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    udelay(100);
    outb(ATA_A_nIEN, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    inb(ctrl->ioaddr + ATA_ERROR);

    /* Waiting for controller to be ready (BSY=0) */
    for(timeout = 0; timeout < 30000; timeout++)
    {
        status = inb(ctrl->ioaddr + ATA_STATUS);
        if(!(status & ATA_S_BSY))
            break;

        udelay(100);
    }

    if(timeout == 30000)
    {
        printk("[ide] timeout 1\n");
        return -EIO;
    }

    /* Check for ERR bit to be cleared */
    if(inb(ctrl->ioaddr + ATA_STATUS) & ATA_S_ERROR)
    {
        printk("err bit set\n");
        return -EIO;
    }

    /* Write to registers */
    outb(ATA_A_nIEN | ATA_A_4BIT, ctrl->ioaddr + ATA_DEVICE_CONTROL);
    outb(1, ctrl->ioaddr + 1);
    outb(0, ctrl->ioaddr + ATA_PRECOMP);
    outb(1, ctrl->ioaddr + ATA_SECTOR_COUNT);
    outb(sect, ctrl->ioaddr + ATA_SECTOR_NUMBER);
    outb(cyl_lo, ctrl->ioaddr + ATA_CYL_LSB);
    outb(cyl_hi, ctrl->ioaddr + ATA_CYL_MSB);
    outb(ATA_D_IBM
         | ((dev->id == IDE_MASTER) ? ATA_D_MASTER : ATA_D_SLAVE)
         | head, 
         ctrl->ioaddr + ATA_DRIVE);

    /* ATA-4 says to wait 400nsec here, but it doesn't change anything ! */
    udelay(100);

    /* For the moment, we don't care about the operation type => always
       read */
    if(op_type == IDE_READ)
    {
        outb(ATA_C_READ, ctrl->ioaddr + ATA_CMD);
    }
    else if(op_type == IDE_WRITE)
    {
        outb(ATA_C_WRITE, ctrl->ioaddr + ATA_CMD);
    }

    /* Wait for controller to be ready (BSY=0) */
    for(timeout = 0; timeout < 30000; timeout++)
    {
        status = inb(ctrl->ioaddr + ATA_STATUS);
        if(!(status & ATA_S_BSY))
            break;

        udelay(100);
    }

    if(timeout >= 30000)
    {
        printk("timeout 2\n");
        return -EIO;
    }

    /* Check for ERR to be cleared */
    if(inb(ctrl->ioaddr + ATA_STATUS) & ATA_S_ERROR)
    {
        printk("err bit set\n");
        return -EIO;
    }

    /* Check for DRQ to be set */
    if(!(inb(ctrl->ioaddr + ATA_STATUS) & ATA_S_DRQ))
    {
        printk("drq not set\n");
        return -EIO;
    }

    addr = ctrl->ioaddr;
    /* Read the data */
    if(op_type == IDE_READ)
    {
        if(owner != NULL && owner->kernel == 0) set_cr3(mm_get_phys_cr3(owner->space));

        int nbread = 0;
        unsigned short w;

        // 1st drop the offset first ones
        for(i = 0; i < (offset>>1); ++i)
        {
            w = inw(addr);
            nbread++;
        }

        // is there a remaining byte ?
        if((offset & 1)==1 && size > 0)
        {
            w = inw(addr);
            nbread++;
            unsigned char * pch = (unsigned char *)(&w); 
            buffer[0]=pch[1];
            ++buffer;
            --size;
        }

        unsigned short * bufferw = (unsigned short *) buffer;

        for(i = 0; i < (size>>1) ; i++)
        {
            w = inw(addr);
            bufferw[i] = w;
            nbread++;
        }

        // is there a remaining byte ?
        if(size & 1)
        {
            w = inw(addr);
            nbread++;
            unsigned char * pch = (unsigned char *)(&w);
            buffer[size-1] = pch[0];
        }

        // eventually read the remainings data
        for(i = nbread; i < 256; i++) w = inw(addr);

        if(owner != NULL && owner->kernel == 0) get_system_cr3();
    }
    else if(op_type == IDE_WRITE)
    {
        if(owner != NULL && owner->kernel == 0) set_cr3(mm_get_phys_cr3(owner->space));

        int nbwrite = 0;
        unsigned short w;
        // first write some zero
        for(i = 0; i < (offset>>1); ++i)
        {
            outw(0, addr);
            nbwrite++;
        }
        // is there a remaining byte ?
        if((offset & 1)==1 && size > 0)
        {
            unsigned char * pch = (unsigned char *)(&w);
            pch[0] = 0;
            pch[1] = buffer[0];
            outw(w, addr);
            nbwrite++;
            ++buffer;
            --size;
        }

        unsigned short * bufferw = (unsigned short *) buffer;

        for(i = 0; i < (size>>1) ; i++)
        {
            outw(bufferw[i],addr);
            nbwrite++;
        }

        // is there a remaining byte ?
        if(size & 1)
        {
            unsigned char * pch = (unsigned char *)(&w);
            pch[0] = buffer[size-1];
            pch[1] = 0;
            outw(w, addr);
            nbwrite++;
        }

        // eventually write 0 paddings
        for(i = nbwrite; i < 256; i++) outw(0,addr);

        if(owner != NULL && owner->kernel == 0) get_system_cr3();

    }

    return 0;
}

#define MIN(a,b) ((a<b)?a:b)

static ssize_t disk_access_block(struct block_dev* device, struct process * p, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size, int op_type, int partition)
{
    off_t a_block_offset;
    off_t a_byte_offset;
    ssize_t a_block_number;
    ssize_t a_last_byte_size;


    ide_device_t * device_ide;

    if(partition)
    {
        struct ide_part_device * part_device = (struct ide_part_device *) device->data;

        block_offset += part_device->partition_info.sect_sb;
        device_ide = part_device->device_ide;
    }
    else
    {
        device_ide=(ide_device_t *) device->data;
    }

    //printk("disk_access_block block_offset = %d byte_offset = %d byte_size = %d\n",block_offset,byte_offset,byte_size);

    compute_block_offset(block_offset,byte_offset,byte_size,device,&a_block_offset,&a_byte_offset,&a_block_number,&a_last_byte_size);

    //printk("compute_block_offset : a_block_offset = %d a_byte_offset = %d a_block_number = %d a_last_byte_size = %d\n",a_block_offset,a_byte_offset,a_block_number,a_last_byte_size);

    unsigned char * a_buffer = (unsigned char*) buffer;

    size_t access_byte = 0;

    int res;

    if(a_byte_offset!=0)
    {
        mutex_lock(device_ide->mutex);
        res = _ide_io_polled_operation( device_ide,
                                        op_type,
                                        a_block_offset,
                                        a_byte_offset,
                                        MIN((device->bloc_size - a_byte_offset),byte_size),
                                        a_buffer,
                                        p);

        mutex_unlock(device_ide->mutex);
        if (res < 0)
        {
            return res;
        }
        if(! (byte_size > (device->bloc_size - a_byte_offset)))
        {
            // no more to read, return now
            return byte_size;
        }
        access_byte += (device->bloc_size - a_byte_offset);
        a_buffer += (device->bloc_size - a_byte_offset);
        ++ a_block_offset;
    }

    int i;

    for(i=0; i<a_block_number; ++i)
    {
        mutex_lock(device_ide->mutex);
        res = _ide_io_polled_operation(	device_ide, 
                                        op_type,
                                        a_block_offset,
                                        0,
                                        device->bloc_size,
                                        a_buffer,
                                        p);
        mutex_unlock(device_ide->mutex);
        if (res < 0)
        {
            return access_byte;
        }
        access_byte += device->bloc_size;
        a_buffer += device->bloc_size;
        ++ a_block_offset;
    }

    if(a_last_byte_size!=0)
    {
        mutex_lock(device_ide->mutex);
        res = _ide_io_polled_operation(	device_ide, 
                                        op_type,
                                        a_block_offset,
                                        0,
                                        a_last_byte_size,
                                        a_buffer,
                                        p);
        mutex_unlock(device_ide->mutex);
        if (res < 0)
        {
            return access_byte;
        }
        access_byte += a_last_byte_size;
    }
    return access_byte;

}



static ssize_t part_devfs_read(char * dest,ssize_t nb,struct fichier * fich)
{
    struct block_dev* device = (struct block_dev*) fich->data;
    ssize_t size = disk_access_block(device, fich->owner, (void *) dest, 0, fich->pos, nb, IDE_READ, 1);
    if (size < 0) return size;
    fich->pos += size;
    return size;
}

static ssize_t part_devfs_write(const char * src,ssize_t nb,struct fichier * fich)
{
    struct block_dev* device = (struct block_dev*) fich->data;
    ssize_t size = disk_access_block(device, fich->owner, (void *) src, 0, fich->pos, nb, IDE_WRITE, 1);
    if (size < 0) return size;
    fich->pos += size;
    return size;
}

static int part_devfs_close(struct fichier * fich)
{
    // nothing special
    return 0;
}

static int part_devfs_open(struct fichier * fich, int type, struct block_dev * device)
{
    if ((type & O_RDONLY) == O_RDONLY)
    {
        fich->read=part_devfs_read;
    }
    else
    {
        fich->read=NULL;
    }
    if ((type & O_WRONLY) == O_WRONLY)
    {
        fich->write=part_devfs_write;
    }
    else
    {
        fich->write=NULL;
    }
    fich->close = part_devfs_close;
    fich->ioctl = NULL;
    fich->data = (void*) device;
    fich->pos = 0;

    return 0;

}

static ssize_t part_block_read(struct block_dev* block_device, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return disk_access_block(block_device, dest, (void *) buffer, block_offset, byte_offset, byte_size, IDE_READ, 1);
}

static ssize_t part_block_write(struct block_dev* block_device, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return disk_access_block(block_device, from, (void *) buffer, block_offset, byte_offset, byte_size, IDE_WRITE, 1);
}

static int part_block_close(struct block_dev* block_device)
{
    // free internal stff
    kfree(block_device->data);
    return 0;
}

static ssize_t ide_devfs_read(char * dest,ssize_t nb,struct fichier * fich)
{
    struct block_dev* device = (struct block_dev*) fich->data;
    ssize_t size = disk_access_block(device, fich->owner, (void *) dest, 0, fich->pos, nb, IDE_READ, 0);
    if (size < 0) return size;
    fich->pos += size;
    return size;
}

static ssize_t ide_devfs_write(const char * src,ssize_t nb,struct fichier * fich)
{
    struct block_dev* device = (struct block_dev*) fich->data;
    ssize_t size = disk_access_block(device, fich->owner, (void *) src, 0, fich->pos, nb, IDE_WRITE, 0);
    if (size < 0) return size;
    fich->pos += size;
    return size;
}

static int ide_devfs_close(struct fichier * fich)
{
    // nothing special
    return 0;
}

static int ide_devfs_open(struct fichier * fich, int type, struct block_dev * device)
{
    if ((type & O_RDONLY) == O_RDONLY)
    {
        fich->read=ide_devfs_read;
    }
    else
    {
        fich->read=NULL;
    }
    if ((type & O_WRONLY) == O_WRONLY)
    {
        fich->write=ide_devfs_write;
    }
    else
    {
        fich->write=NULL;
    }
    fich->close = ide_devfs_close;
    fich->ioctl = NULL;
    fich->data = (void*) device;
    fich->pos = 0;

    return 0;
}

static ssize_t ide_block_read(struct block_dev* block_device, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return disk_access_block(block_device, dest, (void *) buffer, block_offset, byte_offset, byte_size, IDE_READ, 0);
}

static ssize_t ide_block_write(struct block_dev* block_device, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size)
{
    return disk_access_block(block_device, from, (void *) buffer, block_offset, byte_offset, byte_size, IDE_WRITE, 0);
}

static int ide_block_close(struct block_dev* block_device)
{
    // Nothing to do
    return 0;
}


struct block_driver block_driver_ide __driver_block =
{
    .name = "hd",
    .init = init_hd,
    .close = close_hd,
    .get_device = get_device_hd,
    .next = 0
};


/*

   static int _ide_get_device_size(const struct ures *ures, 
   size_t *out_block_size, 
   int *out_block_count)
   {
   ide_device_t *device;

   CONCEPTION_ASSERT(ures->view != NULL);
   CONCEPTION_ASSERT(ures->view->iid == INTERFACE_BLOCK_ID);

   device = (ide_device_t *) ures->view->view_data;

   CONCEPTION_ASSERT(device != NULL);

 *out_block_size = device->blk_size;
 *out_block_count = device->block_count;

 return 0;
 }

*/
