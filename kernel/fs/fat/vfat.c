/* fat.c - FAT filesystem */
/*
 *  GRUB  --  GRand Unified Bootloader
 *  Copyright (C) 2000,2001,2002,2003,2004,2005  Free Software Foundation, Inc.
 *
 *  This program iskfree software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the kfree Software
 *  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <btypes.h>
#include <barbux.h>
#include <block.h>
#include <vfs.h>
#include <kalloc.h>
#include <console.h>
#include <error.h>
#include <string.h>
#include <ctype.h>
#include <process.h>
#include <fs.h>
#include <stat.h>
#include <features.h>

#define FAT_DIR_ENTRY_SIZE    32

#define FAT_ATTR_READ_ONLY    0x01
#define FAT_ATTR_HIDDEN       0x02
#define FAT_ATTR_SYSTEM       0x04
#define FAT_ATTR_VOLUME_ID    0x08
#define FAT_ATTR_DIRECTORY    0x10
#define FAT_ATTR_ARCHIVE      0x20

#define FAT_ATTR_LONG_NAME    (FAT_ATTR_READ_ONLY \
                             | FAT_ATTR_HIDDEN \
                             | FAT_ATTR_SYSTEM \
                             | FAT_ATTR_VOLUME_ID)
#define FAT_ATTR_VALID    (FAT_ATTR_READ_ONLY \
                         | FAT_ATTR_HIDDEN \
                         | FAT_ATTR_SYSTEM \
                         | FAT_ATTR_DIRECTORY \
                         | FAT_ATTR_ARCHIVE)

struct fat_bpb
{
    uint8_t jmp_boot[3];
    uint8_t oem_name[8];
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t num_reserved_sectors;
    uint8_t num_fats;
    uint16_t num_root_entries;
    uint16_t num_total_sectors_16;
    uint8_t media;
    uint16_t sectors_per_fat_16;
    uint16_t sectors_per_track;
    uint16_t num_heads;
    uint32_t num_hidden_sectors;
    uint32_t num_total_sectors_32;

    /* The following fields are only used by FAT32.  */
    uint32_t sectors_per_fat_32;
    uint16_t extended_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info;
    uint16_t backup_boot_sector;
} __attribute__ ((packed));

struct fat_dir_entry
{
    uint8_t name[11];
    uint8_t attr;
    uint8_t nt_reserved;
    uint8_t c_time_tenth;
    uint16_t c_time;
    uint16_t c_date;
    uint16_t a_date;
    uint16_t first_cluster_high;
    uint16_t w_time;
    uint16_t w_date;
    uint16_t first_cluster_low;
    uint32_t file_size;
} __attribute__ ((packed));

struct fat_long_name_entry
{
    uint8_t id;
    uint16_t name1[5];
    uint8_t attr;
    uint8_t reserved;
    uint8_t checksum;
    uint16_t name2[6];
    uint16_t first_cluster;
    uint16_t name3[2];
} __attribute__ ((packed));

struct fat_data
{
    int logical_sector_bits;
    uint32_t num_sectors;

    uint16_t fat_sector;
    uint32_t sectors_per_fat;
    int fat_size;

    uint32_t root_cluster;
    uint32_t root_sector;
    uint32_t num_root_sectors;

    int cluster_bits;
    uint32_t cluster_eof_mark;
    uint32_t cluster_sector;
    uint32_t num_clusters;

    struct block_dev * device;
};

struct fat_file
{
    uint8_t attr;
    ssize_t file_size;
    uint32_t file_cluster;
    uint32_t cur_cluster_num;
    uint32_t cur_cluster;

    struct fat_data * data;

};


static int fat_open (struct fichier * fich,const char * name,int type,struct vfs_rep * vfs);
static ssize_t fat_read_data (struct fat_file *fich, off_t offset, size_t len, struct process * p, char *buf);
static char * fat_find_dir (struct fat_file *data, const char *path);
static ssize_t fat_read (char * dest,ssize_t nb,struct fichier * fich);
static err_t fat_close (struct fichier * fich);
static err_t fat_label (char *label, struct vfs_rep * vfs);

static int fat_log2 (unsigned x)
{
    int i;

    if (x == 0)
        return -1;

    for (i = 0; (x & 1) == 0; i++)
        x >>= 1;

    if (x != 1)
        return -1;

    return i;
}

static int fat_init(struct fs_driver* driver)
{
    return 0;
}


static int fat_mount (struct vfs_rep * racine, struct block_dev * dev,struct fs_driver* driver)
{
    struct fat_bpb bpb;
    struct fat_data *data = 0;
    uint32_t first_fat, magic;
    const char *error = NULL;

    if (!dev || !racine)
    {
        error = "no dev/root";
        goto fail;
    }

    data = (struct fat_data *) kalloc (sizeof (*data));
    if (! data)
    {
        error = "out of kernel memory";
        goto fail;
    }

    data->device = dev;

    /* Read the BPB.  */
    int res = dev->read(dev, proc0, &bpb, 0, 0, sizeof (bpb));
    if (res != sizeof (bpb))
    {
        error = "I/O error";
        goto fail;
    }

    /* Get the sizes of logical sectors and clusters.  */
    data->logical_sector_bits =
        fat_log2 (le_to_cpu16 (bpb.bytes_per_sector));

    if (data->logical_sector_bits < dev->bloc_size_bit)
    {
        error = "bad logical sector size";
        goto fail;
    }

    data->logical_sector_bits -= dev->bloc_size_bit;

    data->cluster_bits = fat_log2 (bpb.sectors_per_cluster);
    if (data->cluster_bits < 0)
    {
        error = "bad cluster size";
        goto fail;
    }

    data->cluster_bits += data->logical_sector_bits;

    /* Get information about FATs.  */
    data->fat_sector = (le_to_cpu16 (bpb.num_reserved_sectors)
                        << data->logical_sector_bits);

    if (data->fat_sector == 0)
    {
        error = "fat sector is zero";
        goto fail;
    }

    data->sectors_per_fat = ((bpb.sectors_per_fat_16
                              ? le_to_cpu16 (bpb.sectors_per_fat_16)
                              : le_to_cpu32 (bpb.sectors_per_fat_32))
                             << data->logical_sector_bits);

    if (data->sectors_per_fat == 0)
    {
        error = "no sectors per fat";
        goto fail;
    }

    /* Get the number of sectors in this volume.  */
    data->num_sectors = ((bpb.num_total_sectors_16
                          ? le_to_cpu16 (bpb.num_total_sectors_16)
                          : le_to_cpu32 (bpb.num_total_sectors_32))
                         << data->logical_sector_bits);

    if (data->num_sectors == 0)
    {
        error = "zero sector count";
        goto fail;
    }

    /* Get information about the root directory.  */
    if (bpb.num_fats == 0)
    {
        error = "root directory has 0 fats";
        goto fail;
    }

    data->root_sector = data->fat_sector + bpb.num_fats * data->sectors_per_fat;
    data->num_root_sectors
        = ((((uint32_t) le_to_cpu16 (bpb.num_root_entries)
             * FAT_DIR_ENTRY_SIZE
             + le_to_cpu16 (bpb.bytes_per_sector) - 1)
            >> (data->logical_sector_bits + dev->bloc_size_bit))
           << (data->logical_sector_bits));

    data->cluster_sector = data->root_sector + data->num_root_sectors;
    data->num_clusters = (((data->num_sectors - data->cluster_sector)
                           >> (data->cluster_bits + data->logical_sector_bits))
                          + 2);

    if (data->num_clusters <= 2)
    {
        error = "cluster count less than 2";
        goto fail;
    }

    if (! bpb.sectors_per_fat_16)
    {
        /* FAT32.  */
        uint16_t flags = le_to_cpu16 (bpb.extended_flags);

        data->root_cluster = le_to_cpu32 (bpb.root_cluster);
        data->fat_size = 32;
        data->cluster_eof_mark = 0x0ffffff8;

        if (flags & 0x80)
        {
            /* Get an active FAT.  */
            unsigned active_fat = flags & 0xf;

            if (active_fat >= bpb.num_fats)
            {
                goto fail;
            }

            data->fat_sector += active_fat * data->sectors_per_fat;
        }

        if (bpb.num_root_entries != 0 || bpb.fs_version != 0)
        {
            goto fail;
        }
    }
    else
    {
        /* FAT12 or FAT16.  */
        data->root_cluster = ~0UL;

        if (data->num_clusters <= 4085 + 2)
        {
            /* FAT12.  */
            data->fat_size = 12;
            data->cluster_eof_mark = 0x0ff8;
        }
        else
        {
            /* FAT16.  */
            data->fat_size = 16;
            data->cluster_eof_mark = 0xfff8;
        }
    }

    /* More sanity checks.  */
    if (data->num_sectors <= data->fat_sector)
    {
        goto fail;
    }

    if (dev->read(dev, proc0, &first_fat,
                  data->fat_sector,
                  0,
                  sizeof (first_fat)) != sizeof (first_fat))
    {
        error = "I/O error";
        goto fail;
    }

    first_fat = le_to_cpu32 (first_fat);

    if (data->fat_size == 32)
    {
        first_fat &= 0x0fffffff;
        magic = 0x0fffff00;
    }
    else if (data->fat_size == 16)
    {
        first_fat &= 0x0000ffff;
        magic = 0xff00;
    }
    else
    {
        first_fat &= 0x00000fff;
        magic = 0x0f00;
    }

    /* Ignore the 3rd bit, because some BIOSes assigns 0xF0 to the media
       descriptor, even if it is a so-called superfloppy (e.g. an USB key).
       The check may be too strict for this kind of stupid BIOSes, as
       they overwrite the media descriptor.  */
    if ((first_fat | 0x8) != (magic | bpb.media | 0x8))
    {
        goto fail;
    }

    racine->data = data;
    racine->open = fat_open;
    racine->label = fat_label;

    return 0;

fail:

    kfree (data);
    if (error != NULL)
        printk("fat_mount(): unable to mount filesystem: %s\n", error);
    else
        printk("fat_mount(): unable to mount filesystem\n");

    return -1;
}


static ssize_t fat_read_data (struct fat_file *fich, off_t offset, size_t len, struct process * p, char *buf)
{
    size_t size;
    uint32_t logical_cluster;
    unsigned logical_cluster_bits;
    ssize_t ret = 0;
    unsigned long sector;
    const struct fat_data * data = fich->data;
    struct block_dev * dev = data->device;

    /* This is a special case. FAT12 and FAT16 doesn't have the root directory
       in clusters.  */
    if (fich->file_cluster == ~0UL)
    {
        if ((uint32_t) offset >= (data->num_root_sectors << dev->bloc_size_bit))
            return 0;
        size = (data->num_root_sectors << dev->bloc_size_bit) - offset;
        if (size > len)
        {
            size = len;
        }

        if (dev->read(dev,p,buf, data->root_sector, offset, size)!=size)
        {
            return -1;
        }

        return size;
    }

    /* Calculate the logical cluster number and offset.  */
    logical_cluster_bits = (data->cluster_bits
                            + data->logical_sector_bits
                            + dev->bloc_size_bit);
    logical_cluster = offset >> logical_cluster_bits;
    offset &= (1 << logical_cluster_bits) - 1;

    if (logical_cluster < fich->cur_cluster_num)
    {
        fich->cur_cluster_num = 0;
        fich->cur_cluster = fich->file_cluster;
    }
    while (len)
    {
        while (logical_cluster > fich->cur_cluster_num)
        {
            /* Find next cluster.  */
            uint32_t next_cluster = 0;
            unsigned long fat_offset;

            switch (data->fat_size)
            {
            case 32:
                fat_offset = fich->cur_cluster << 2;
                break;
            case 16:
                fat_offset = fich->cur_cluster << 1;
                break;
            default:
                /* case 12: */
                fat_offset = fich->cur_cluster + (fich->cur_cluster >> 1);
                break;
            }

            /* Read the FAT.  */
            int res = dev->read(dev, proc0, &next_cluster, data->fat_sector, fat_offset, (data->fat_size + 7) >> 3);
            if (res!=((data->fat_size + 7) >> 3))
            {
                return -1;
            }
            next_cluster = le_to_cpu32 (next_cluster);
            switch (data->fat_size)
            {
            case 32:
                next_cluster &= 0x0FFFFFFF;
                break;
            case 16:
                next_cluster &= 0xFFFF;
                break;
            case 12:
                if (fich->cur_cluster & 1)
                    next_cluster >>= 4;

                next_cluster &= 0x0FFF;
                break;
            }

            /* Check the end.  */
            if (next_cluster >= data->cluster_eof_mark)
            {
                printk("here ?\n");
                return ret;
            }

            if (next_cluster < 2 || next_cluster >= data->num_clusters)
            {
                error (ERR_BAD_FS, "invalid cluster %u",
                       next_cluster);
                return -1;
            }

            fich->cur_cluster = next_cluster;
            fich->cur_cluster_num++;
        }

        /* Read the data here.  */
        sector = (data->cluster_sector
                  + ((fich->cur_cluster - 2)
                     << (data->cluster_bits + data->logical_sector_bits)));
        size = (1 << logical_cluster_bits) - offset;
        if (size > len)
            size = len;

        int res = dev->read(dev,p,buf,sector, offset, size);

        if (res < 0)
        {
            return res;
        }


        len -= size;
        buf += size;
        ret += size;
        logical_cluster++;
        offset = 0;
    }

    return ret;
}


/* Find the underlying directory or file in PATH and return the
   next path. If there is no next path or an error occurs, return NULL. */
static char * fat_find_dir (struct fat_file *data, const char *path)
{
    struct fat_dir_entry dir;
    char *dirname, *dirp;
    char *filename, *filep = 0;
    uint16_t *unibuf;
    int slot = -1, slots = -1;
    int checksum = -1;
    ssize_t offset = -sizeof(dir);


    if (! (data->attr & FAT_ATTR_DIRECTORY))
    {
        error (ERR_BAD_FILE_TYPE, "not a directory");
        return 0;
    }

    /* Extract a directory name.  */
    while (*path == '/')
        path++;

    dirp = strchr (path, '/');
    if (dirp)
    {
        unsigned len = dirp - path;

        dirname = kalloc (len + 1);
        if (! dirname)
            return 0;

        memcpy (dirname, path, len);
        dirname[len] = '\0';
    }
    else
    {
        /* This is actually a file.  */
        dirname = strdup (path);
        if (! dirname)
            return 0;
    }

    /* Allocate space enough to hold a long name.  */
    filename = kalloc (0x40 * 13 * 4 + 1);
    unibuf = (uint16_t *) kalloc (0x40 * 13 * 2);
    if (! filename || ! unibuf)
    {
        kfree (filename);
        kfree (unibuf);
        kfree (dirname);
        return 0;
    }

    while (1)
    {
        unsigned i;

        /* Adjust the offset.  */
        offset += sizeof (dir);

        /* Read a directory entry.  */
        int res = fat_read_data (data, offset, sizeof (dir), proc0, (char *) &dir);
        if (res    != sizeof(dir) || dir.name[0] == 0)
        {

            if (errno == ERR_NONE)
                error (ERR_FILE_NOT_FOUND, "file not found");

            break;
        }

        /* Handle long name entries.  */
        if (dir.attr == FAT_ATTR_LONG_NAME)
        {
            struct fat_long_name_entry *long_name
                = (struct fat_long_name_entry *) &dir;
            uint8_t id = long_name->id;

            if (id & 0x40)
            {
                id &= 0x3f;
                slots = slot = id;
                checksum = long_name->checksum;
            }

            if (id != slot || slot == 0 || checksum != long_name->checksum)
            {
                checksum = -1;
                continue;
            }

            slot--;
            memcpy (unibuf + slot * 13, long_name->name1, 5 * 2);
            memcpy (unibuf + slot * 13 + 5, long_name->name2, 6 * 2);
            memcpy (unibuf + slot * 13 + 11, long_name->name3, 2 * 2);
            continue;
        }

        /* Check if this entry is valid.  */
        if (dir.name[0] == 0xe5 || (dir.attr & ~FAT_ATTR_VALID))
            continue;

        /* This is a workaround for Japanese.  */
        if (dir.name[0] == 0x05)
            dir.name[0] = 0xe5;

        if (checksum != -1 && slot == 0)
        {
            uint8_t sum;

            for (sum = 0, i = 0; i < sizeof (dir.name); i++)
                sum = ((sum >> 1) | (sum << 7)) + dir.name[i];

            if (sum == checksum)
            {
                int u;

                for (u = 0; u < slots * 13; u++)
                    unibuf[u] = le_to_cpu16 (unibuf[u]);

                *utf16_to_utf8 ((uint8_t *) filename, unibuf,
                                slots * 13) = '\0';

                if (strcmp (dirname, filename) == 0)
                {
                    break;
                }
            }

            checksum = -1;
        }

        /* Convert the 8.3 file name.  */
        filep = filename;

        for (i = 0; i < 8 && dir.name[i] && ! isspace (dir.name[i]); i++)
            *filep++ = tolower (dir.name[i]);

        *filep = '.';

        for (i = 8; i < 11 && dir.name[i] && ! isspace (dir.name[i]); i++)
            *++filep = tolower (dir.name[i]);

        if (*filep != '.')
            filep++;

        *filep = '\0';

        if (strcmp (dirname, filename) == 0)
        {
            break;
        }
    }


    kfree (unibuf);
    kfree (filename);
    kfree (dirname);

    data->attr = dir.attr;
    data->file_size = le_to_cpu32 (dir.file_size);
    data->file_cluster = ((le_to_cpu16 (dir.first_cluster_high) << 16)
                          | le_to_cpu16 (dir.first_cluster_low));
    data->cur_cluster_num = ~0UL;


    return dirp;
}


#if 0
static err_t fat_dir (device_t device, const char *path, int (*hook) (const char *filename, int dir))
{
    struct fat_data *data = 0;
    disk_t disk = device->disk;
    size_t len;
    char *dirname = 0;
    char *p;

    data = fat_mount (disk);
    if (! data)
        goto fail;

    /* Make sure that DIRNAME terminates with '/'.  */
    len = strlen (path);
    dirname = kalloc (len + 1 + 1);
    if (! dirname)
        goto fail;
    memcpy (dirname, path, len);
    p = dirname + len;
    if (path[len - 1] != '/')
        *p++ = '/';
    *p = '\0';
    p = dirname;

    do
    {
        p = fat_find_dir (disk, data, p, hook);
    }
    while (p && errno == ERR_NONE);

fail:

    kfree (dirname);
    kfree (data);

    return errno;
}
#endif

static int fat_fstat(struct stat *buf, struct fichier * fich)
{
    struct stat a_stat;
    a_stat.st_size=fich->size;

    set_cr3(mm_get_phys_cr3(fich->owner->space));
    memcpy(buf, &a_stat, sizeof(struct stat));
    get_system_cr3();

    return 0;
}

static int fat_open (struct fichier * fich,const char * name,int type,struct vfs_rep * vfs)
{
    struct fat_data *data = 0;
    char *p = (char *) name;

    struct fat_file * aFile = 0;

    aFile = kalloc(sizeof(struct fat_file));

    if (!aFile)
        goto fail;

    data = vfs->data;
    if (!data)
        goto fail2;

    aFile->data=data;


    /* Start from the root directory.  */
    aFile->file_cluster = data->root_cluster;
    aFile->cur_cluster_num = ~0UL;
    aFile->attr = FAT_ATTR_DIRECTORY;

    do
    {
        errno = ERR_NONE;
        p = fat_find_dir (aFile, p);
        if (errno != ERR_NONE)
            goto fail2;
    }
    while (p);

    if (aFile->attr & FAT_ATTR_DIRECTORY)
    {
        // Hum, this is a directory ...
    }

    fich->data = aFile;
    fich->read = fat_read;
    fich->write = NULL;
    fich->ioctl = NULL;
    fich->close = fat_close;
    fich->fstat = fat_fstat;
    fich->size = aFile->file_size;
    fich->pos = 0;
    return ERR_NONE;

fail2:
    kfree(aFile);

fail:

    return (errno != ERR_NONE) ? -errno : -1;
}

static ssize_t fat_read (char * dest,ssize_t nb,struct fichier * fich)
{
    int res;
    if (fich->pos >= fich->size)
        return 0;
    if (nb > fich->size - fich->pos)
        nb = fich->size - fich->pos;
    res = fat_read_data ((struct fat_file*) fich->data, fich->pos, nb, fich->owner, dest);
    if (res > 0)
        fich->pos += res;
    return res;
}

static err_t fat_close (struct fichier * fich)
{
    kfree (fich->data);

    return 0;
}

static err_t fat_label (char *label, struct vfs_rep * vfs)
{
    struct fat_data *data = vfs->data;
    ssize_t offset = -sizeof(struct fat_dir_entry);

    struct fat_file aFile;
    aFile.file_cluster = data->root_cluster;
    aFile.cur_cluster_num = ~0UL;
    aFile.attr = FAT_ATTR_DIRECTORY;
    aFile.data = data;

    while (1)
    {
        struct fat_dir_entry dir;

        /* Adjust the offset.  */
        offset += sizeof (dir);

        /* Read a directory entry.  */
        if ((fat_read_data (&aFile, offset, sizeof (dir), proc0, (char *) &dir) != sizeof (dir)) || dir.name[0] == 0)
        {
            if (errno != ERR_NONE)
                goto fail;
            else
            {
                *label = 0;
                return ERR_NONE;
            }
        }

        if (dir.attr == FAT_ATTR_VOLUME_ID)
        {
            strncpy(label, (char*) dir.name, 11);
            return ERR_NONE;
        }
    }

    *label = 0;

fail:

    return errno;
}


struct fs_driver fat_fs __driver_fs =
{
    .name = "vfat",
    .mount = fat_mount,
    .init = fat_init,
    .next = 0
};


