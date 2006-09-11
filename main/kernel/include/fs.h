/* $Id: fs.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */
#ifndef __FS_BARBUX_HEADER_FILE
#define __FS_BARBUX_HEADER_FILE

#define READ 0
#define WRITE 1
#define BLOCK_SIZE 1024

struct vfs_rep;
struct block_dev;

struct fs_driver
{
	const char * name;
	int (*init)(struct fs_driver*);
	int (*mount)(struct vfs_rep * racine, struct block_dev * device,struct fs_driver*);
	struct fs_driver * next;
};

void init_all_fs_drivers();
struct fs_driver * get_first_fs_drivers();
struct fs_driver * get_next_fs(struct fs_driver *);
struct fs_driver * get_fs_by_name(const char * name);

#define __driver_fs __attribute__ ((used,__section__(".driver.fs")))

#endif

