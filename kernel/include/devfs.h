/* $Id: devfs.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


#ifndef __BARBUX_DEVFS_HEADER_FILE
#define __BARBUX_DEVFS_HEADER_FILE

struct char_dev;
struct block_dev;

int devfs_register_char(const char * name, struct char_dev * device);
int devfs_register_block(const char * name, struct block_dev * device);
int devfs_unregister(const char * name);

struct char_dev * devfs_get_char(const char * name);
struct block_dev * devfs_get_block(const char * name);

#endif
