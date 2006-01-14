/* $Id: hd.c,v 1.3 2006/01/14 15:16:42 barbux Exp $ */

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

struct idedev
{
    ide_device_t * device;
    mutex_t mutex;
};

typedef struct secteur_0 {
	unsigned char mbr[0x1be];
	dsk_part_t part1;
	dsk_part_t part2;
	dsk_part_t part3;
	dsk_part_t part4;
	unsigned char magic[2];
	struct idedev * device;
} __attribute__((packed)) secteur_0_t;

secteur_0_t * sec_0;
dsk_part_t * partitions;
secteur_0_t ** sec_0_part;
static struct idedev device_ide0;  // primary master
static struct idedev device_ide1;  // primary slave
static struct idedev device_ide2;  // secondary master
static struct idedev device_ide3;  // secondary slave
    
static int register_devices(void);


void do_hd()
{
    //rien
}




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
	  ctrl->devices[IDE_MASTER].type = IDE_DEV_ATA;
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
	  ctrl->devices[IDE_MASTER].type = IDE_DEV_ATA;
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
  outb(ATA_D_IBM | (dev->id == IDE_MASTER) ? ATA_D_MASTER : ATA_D_SLAVE, 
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
 *  -# Register them to the devfs
 *
 * @param ctrl The controller in which the devices to be registered
 * are located
 *
 * @result 0 on success, an error code on failure
 */
static int _ide_register_devices(ide_controller_t *ctrl)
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

	  //result = _ide_register_disk(name, dev);
	  if (result < 0)
	    {
	      continue;
	    }
	}
      else if (ctrl->devices[i].type == IDE_DEV_ATAPI)
	{
	  snprintf(name, sizeof(name), "ide%dcd%d", ctrl->id, i);
	  printk("[ide] Detected CDROM device %s\n", name);
	}
    }
  
  return 0;
}


int init_hd(void)
{
  unsigned int i;
  
  printk ("Initialization du controleur IDE...\n");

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
	sec_0 = kalloc(IDE_MAX_CTRL * sizeof(secteur_0_t));
	partitions = kalloc(IDE_MAX_CTRL * 4 * sizeof(dsk_part_t));
	sec_0_part = kalloc(IDE_MAX_CTRL * 4 * sizeof(secteur_0_t *));
	
      result = _ide_register_devices(ctrl);
      if(result < 0)
	{
	  return result;
	}
    }

  register_devices();
 
  return 0;
}

int ide_open(int param, struct process * p,int type);
int part_open(int param, struct process * p,int type);

static int register_devices(void)
{
    ide_device_t *dev;
    dev = & (controllers[0].devices[0]);
    static int hd_cur = 0;
    static int part_cur = 0;

    if(dev->type != IDE_DEV_NOT_PRESENT) 
    {
	mutex_init(&(device_ide0.mutex),UNLOCKED);
	device_ide0.device = dev;
	devfs_register("hda", ide_open, 0);
	if(dev->type == IDE_DEV_ATA)
	{

	    _ide_io_polled_operation(dev, IDE_READ, 0,(unsigned short *) &(sec_0[hd_cur]),NULL);
	    sec_0[hd_cur].device =&device_ide0;
	    if(sec_0[hd_cur].part1.taille != 0)
	    {
	    	partitions[part_cur] = sec_0[hd_cur].part1;
		sec_0_part[part_cur] = &(sec_0[hd_cur ++]);
	    	devfs_register("hda1", part_open, part_cur++);
	    }
	    if(sec_0[hd_cur-1].part2.taille != 0)
	    {
	    	partitions[part_cur] = sec_0[hd_cur-1].part2;
		sec_0_part[part_cur] = &(sec_0[hd_cur - 1]);
	    	devfs_register("hda2", part_open, part_cur++);
	    }
	    if(sec_0[hd_cur-1].part3.taille != 0)
	    {
	    	partitions[part_cur] = sec_0[hd_cur-1].part3;
		sec_0_part[part_cur] = &(sec_0[hd_cur - 1]);
	    	devfs_register("hda3", part_open, part_cur++);
	    }
	    if(sec_0[hd_cur-1].part4.taille != 0)
	    {
	    	partitions[part_cur] = sec_0[hd_cur-1].part4;
		sec_0_part[part_cur] = &(sec_0[hd_cur - 1]);
	    	devfs_register("hda4", part_open, part_cur++);
	    }
	}
    }
    
    dev = & (controllers[0].devices[1]);
    if(dev->type != IDE_DEV_NOT_PRESENT) 
    {
	mutex_init(&(device_ide1.mutex),UNLOCKED);
	device_ide1.device = dev;
	devfs_register("hdb", ide_open, 1);
    }
    
    dev = & (controllers[1].devices[0]);
    if(dev->type != IDE_DEV_NOT_PRESENT) 
    {
	mutex_init(&(device_ide2.mutex),UNLOCKED);
	device_ide2.device = dev;
	devfs_register("hdc", ide_open, 2);
    }
    
    dev = & (controllers[1].devices[1]);
    if(dev->type != IDE_DEV_NOT_PRESENT) 
    {
	mutex_init(&(device_ide3.mutex),UNLOCKED);
	device_ide3.device = dev;
	devfs_register("hdd", ide_open, 3);
    }
    
    return 0;
} 
	
    
	    

int _ide_io_polled_operation(ide_device_t *dev, int op_type, 
				  int block_start, unsigned short *buffer, struct process *owner)
{
  int timeout, status = 0;
  int i;
  unsigned short cyl_lo, cyl_hi, sect, head;
  ide_controller_t *ctrl;
  unsigned short addr;
  
  ctrl = dev->ctrl;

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
      head   = ((block_start >> 24) & 0x7) | 0x40;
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
        if(owner != NULL) get_cr3(owner->context->cr3);
	for(i = 0; i < 256; i++) buffer[i] = inw(addr);
        if(owner != NULL) get_system_cr3();
    }
  else if(op_type == IDE_WRITE)
    {
      if(owner != NULL) get_cr3(owner->context->cr3);
      for (i = 0; i < 256; i++)	outw(buffer[i], addr);
      if(owner != NULL) get_system_cr3();
      
    }

  return 0;
}


static int ide_read(char * dest,int nb,struct fichier * fich)
{
    int nnb,pos,i;
    struct idedev * hd;
//    printk("IDE Read ...\n");
    nnb = nb >> 9;
    pos = fich->pos >> 9;
    i=0;
    hd = (struct idedev *)fich->data;
    while(nnb>0) 
    {
        mutex_lock(hd->mutex);
//    printk("IDE Mutex Lock ...\n");
	_ide_io_polled_operation(hd->device, IDE_READ, pos,(unsigned short *) dest,fich->owner);
//    printk("IDE Mutex Unlock ...\n");
        mutex_unlock(hd->mutex);
        pos++;
        nnb-=0x200; 
        i+=0x200;
    }
    fich->pos=(pos<<9);
    return i; 
}   

static int ide_write(char * dest,int nb,struct fichier * fich)
{
    int nnb,pos,i;
    struct idedev * hd;
    nnb = nb >> 9;
    pos = fich->pos >> 9;
    i=0;
    hd = (struct idedev *)fich->data;
    while(nnb>0)
    {
        mutex_lock(hd->mutex);
	_ide_io_polled_operation(hd->device, IDE_WRITE, pos,(unsigned short *) dest,fich->owner);
        mutex_unlock(hd->mutex);
        pos++;
        nnb-=0x200; 
        i+=0x200;
    }
    fich->pos=(pos<<9);
    return i;
    
}  

int ide_close(struct fichier * fich)
{
    struct process * p;
    p=fich->owner;
    p->fichier[fich->nb]=NULL;
    kfree(fich);
    return 0;
}

int ide_open(int param, struct process * p,int type)
{
    int i;

    i=get_first_libre(p->fichier);
    if(i==-1) return -6;

    p->fichier[i]=(struct fichier*)kalloc(sizeof(struct fichier));
    p->fichier[i]->nb=i;

    if (param == 0) p->fichier[i]->data = &device_ide0;
    else if (param == 1) p->fichier[i]->data = &device_ide1;
    else if (param == 2) p->fichier[i]->data = &device_ide2;
    else if (param == 3) p->fichier[i]->data = &device_ide3;
    else 
    {
	printk("ide_open : param value %d unexpected\n",param);
	kernel_panic();
    }
    

    p->fichier[i]->pos = 0;
    p->fichier[i]->read = ide_read;
    p->fichier[i]->close = ide_close;
    p->fichier[i]->write = ide_write;
    p->fichier[i]->ioctl = NULL;
    p->fichier[i]->param = param;
    p->fichier[i]->owner = p;

    return i;

}

static int part_write(char * dest,int nb,struct fichier * fich)
{
    int nnb,pos,i;
    dsk_part_t * part;
    struct idedev * hd;
//    printk("IDE Read ...\n");
    part = (dsk_part_t *)fich->data;
    nnb = nb >> 9;
    pos = (fich->pos >> 9) + part->sect_sb;
    i=0;
    hd = (struct idedev *)sec_0_part[fich->param]->device;
    while(nnb>0) 
    {
        mutex_lock(hd->mutex);
	_ide_io_polled_operation(hd->device, IDE_WRITE, pos,(unsigned short *) dest,fich->owner);
        mutex_unlock(hd->mutex);
        pos++;
        nnb-=0x200; 
        i+=0x200;
    }
    fich->pos=(pos << 9) - part->sect_sb;
    return 0;
}   

static int part_read(char * dest,int nb,struct fichier * fich)
{
    int nnb,pos,i;
    dsk_part_t * part;
    struct idedev * hd;
    part = (dsk_part_t *)fich->data;
//    printk("IDE Read ...\n");
    nnb = nb >> 9;
    pos = (fich->pos >> 9) + part->sect_sb;
    i=0;
    hd = (struct idedev *)sec_0_part[fich->param]->device;
    while(nnb>0) 
    {
        mutex_lock(hd->mutex);
//    printk("IDE Mutex Lock ...\n");
	_ide_io_polled_operation(hd->device, IDE_READ, pos,(unsigned short *) dest,fich->owner);
//    printk("IDE Mutex Unlock ...\n");
        mutex_unlock(hd->mutex);
        pos++;
        nnb-=0x200; 
        i+=0x200;
    }
    fich->pos=(pos << 9) - part->sect_sb;
    return i; 
}   


int part_open(int param, struct process * p,int type)
{
    int i;

    i=get_first_libre(p->fichier);
    if(i==-1) return -6;

    p->fichier[i]=(struct fichier*)kalloc(sizeof(struct fichier));
    p->fichier[i]->nb=i;

/*    if (param == 0) p->fichier[i]->data = &;
    else if (param == 1) p->fichier[i]->data = &device_ide1;
    else if (param == 2) p->fichier[i]->data = &device_ide2;
    else if (param == 3) p->fichier[i]->data = &device_ide3;
    else 
    {
	printk("ide_open : param value %d unexpected\n",param);
	kernel_panic();
    }
    
*/
    printk("IDE_OPEN : %d\n", (partitions[param]).sect_sb);
    p->fichier[i]->data = &(partitions[param]);
    printk("IDE_OPEN : %d\n", ((dsk_part_t*)(p->fichier[i]->data))->sect_sb);
    p->fichier[i]->pos = 0;
    p->fichier[i]->read = part_read;
    p->fichier[i]->close = ide_close;
    p->fichier[i]->write = part_write;
    p->fichier[i]->ioctl = NULL;
    p->fichier[i]->param = param;
    p->fichier[i]->owner = p;

    return i;

}

/*

static int _ide_block_read(struct ures *ures, char *buffer, 
				int block_start,
				int *inout_block_count)
{
  ide_device_t *device;
  int block_i;
  int result;

  CONCEPTION_ASSERT(ures->view != NULL);
  CONCEPTION_ASSERT(ures->view->iid == INTERFACE_BLOCK_ID);

  device = (ide_device_t *) ures->view->view_data;

  CONCEPTION_ASSERT(device != NULL);

  for (block_i = block_start ; 
       (block_i < (block_start + *inout_block_count))
	 && (block_i < device->block_count) ;
       block_i++, buffer += device->blk_size)
    {
      result = _ide_io_polled_operation(device, IDE_READ, block_i,
					(unsigned short *) buffer);
      if(result < 0) 
	{
	  return result;
	}
    }

  *inout_block_count = block_i - block_start;
  return 0;
}

static int _ide_block_write(struct ures *ures, const char *buffer, 
				 int block_start,
				 int *inout_block_count)
{
  ide_device_t *device;
  int block_i;
  int result;

  CONCEPTION_ASSERT(ures->view != NULL);
  CONCEPTION_ASSERT(ures->view->iid == INTERFACE_BLOCK_ID);

  device = (ide_device_t *) ures->view->view_data;

  CONCEPTION_ASSERT(device != NULL);

  for (block_i = block_start ; 
       (block_i < (block_start + *inout_block_count))
	 && (block_i < device->block_count) ;
       block_i++, buffer += device->blk_size)
    {
      result = _ide_io_polled_operation(device, IDE_WRITE, block_i,
					(unsigned short *) buffer);
      if(result < 0) 
	{
	  return result;
	}
    }

  *inout_block_count = block_i - block_start;
  return 0;
}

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

struct INTERFACE_BLOCK _ide_blockops = 
  {
    .read = _ide_block_read,
    .write = _ide_block_write,
    .get_device_size = _ide_get_device_size
  };

int _ide_register_disk(char *name, ide_device_t *device)
{
  struct ures *block_ures;
  struct kres *kres;
  struct view *view;
  int result;

  kres = kmalloc(sizeof(struct kres));
  if(kres == NULL)
    {
      return -ENOMEM;
    }

  memset(kres, 0, sizeof(struct kres));

  view = kmalloc(sizeof(struct view));
  if(view == NULL)
    {
      kfree(kres);
      return -ENOMEM;
    }

  memset(view, 0, sizeof(struct view));

  view->iid       = INTERFACE_BLOCK_ID;
  view->nb_ops    = INTERFACE_BLOCK_NB_OPS;
  view->ops       = INTERFACE_OPS(& _ide_blockops);
  view->view_data = device;

  result = kres_add_view(kres, view);
  if(result < 0) 
    {
      kfree(view);
      kfree(kres);
      return result;
    }
  
  result = devfs_register("disk", name, kres, & device->devfs_id);
  if(result < 0)
    {
      kfree(view);
      kfree(kres);
      return result;
    }
  
  result = ures_open(kres, INTERFACE_BLOCK_ID, & block_ures);
  if (result < 0)
    {
      devfs_unregister(device->devfs_id);
      kfree(view);
      kfree(kres);
      return result;      
    }

  result = register_file_view(block_ures);
  if (result < 0)
    {
      ures_close(block_ures);
      devfs_unregister(device->devfs_id);
      kfree(view);
      kfree(kres);
      return result;      
    }

  result = part_detect(name);
  if(result < 0) 
    {
      WARNING("[ide] Partition detection failed on %s\n", name);
    }

  return 0;
}

*/
