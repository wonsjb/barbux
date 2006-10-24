#ifndef __BARBUX_BLOC_INCLUDE_FILE
#define __BARBUX_BLOC_INCLUDE_FILE
#include <btypes.h>

struct fichier;
struct process;

// This structure represent a bloc device
typedef struct block_dev
{
    // Open fonction, mainly for enabling all block device 
    // to register in the devfs
    int (*devfs_open)(struct fichier * fich, int type, struct block_dev * device);
    // Read function
    ssize_t (*read)(struct block_dev*, struct process * dest, void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
    // Write function
    ssize_t (*write)(struct block_dev*, struct process * from, const void * buffer, off_t block_offset, off_t byte_offset, ssize_t byte_size);
    // Un-init function
    int (*close)(struct block_dev*);
    // Size of this device in block
    size_t size;
    // Size of a block in this device
    size_t bloc_size;
    // Size of a block in this device (exprimed as log 2 (bloc_size))
    // this data is valid only if bloc_size is a power of 2
    // when invalid, set to -1
    int bloc_size_bit;
    // driver for this block device
    struct block_driver * driver;
    // Sometimes, we want to chain the block devices
    struct block_dev * next;
    // Private data of this device
    void * data;
} block_dev_t;

struct block_driver
{
    const char * name;
    int (*init)(struct block_driver*);
    int (*close)(struct block_driver*);
    block_dev_t * (*get_device)(const char * param,struct block_driver *);
    struct block_driver * next;
};

// Compute  actual block offset
//			actual byte offset (for the first block)
//			actual number of full block (not including the first one or the last one
//				if they are not full)
//			actual resident size (for the last block)
// given	a block offset
//			a byte offset
//			a byte size
//			a block device
void compute_block_offset(	off_t block_offset, 
                            off_t byte_offset,
                            ssize_t byte_size,
                            struct block_dev * device, 
                            off_t * oblock_offset, 
                            off_t * obyte_offset,
                            ssize_t * oblock_number,
                            ssize_t * olast_byte_size);

void init_all_block_drivers();
struct block_driver * get_first_block_driver();
struct block_driver * get_next_block_driver(struct block_driver *);
struct block_driver * get_block_driver_by_name(const char * name);

#define __driver_block __attribute__ ((used,__section__(".driver.block")))

#endif
