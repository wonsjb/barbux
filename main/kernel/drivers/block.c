
#include <block.h>
#include <string.h>
#include <console.h>


extern struct block_driver block_drivers_beg[];
extern struct block_driver block_drivers_end[];

static struct block_driver * first_block;

void init_all_block_drivers()
{

    first_block = NULL;

    struct block_driver ** block_driver_filler = &first_block;
    struct block_driver * block_driver_iter;
    for (block_driver_iter = block_drivers_beg; block_driver_iter < block_drivers_end; ++block_driver_iter)
    {
        *block_driver_filler = block_driver_iter;
        printk("Will init block device %s\n",block_driver_iter->name);
        int res = block_driver_iter->init(block_driver_iter);
        if (res == 0)
        {
            printk("Block device %s init is OK\n",block_driver_iter->name);
        }
        else
        {
            printk("Block device %s init failed (return code = %d)\n",block_driver_iter->name,res);
        }
        block_driver_filler = &(block_driver_iter->next);
        *block_driver_filler = NULL;
    }

}

struct block_driver * get_first_block()
{
    return first_block;
}

struct block_driver * get_next_block_driver(struct block_driver *driver)
{
    if(!driver) return NULL;
    return driver->next;
}

struct block_driver * get_block_driver_by_name(const char * name)
{
    struct block_driver * ablock = first_block;
    while(ablock!=NULL)
    {
        if (!strncmp(name,ablock->name,255))
        {
            return ablock;
        }
        ablock = ablock->next;
    }
    return NULL;
}

void compute_block_offset(  off_t block_offset,
                            off_t byte_offset,
                            ssize_t byte_size,
                            struct block_dev * device,
                            off_t * oblock_offset,
                            off_t * obyte_offset,
                            ssize_t * oblock_number,
                            ssize_t * olast_byte_size)
{
    off_t a_byte_offset = byte_offset % device->bloc_size;
    off_t a_block_offset = block_offset + ( byte_offset >> device->bloc_size_bit );
    ssize_t a_last_byte_size;
    ssize_t a_block_number;

    // first case, we ask for data aligned on a block
    if (a_byte_offset == 0)
    {
        a_last_byte_size = byte_size % device->bloc_size;
        a_block_number = byte_size >> device->bloc_size_bit;
    }
    // then other case : all data are in the same block
    else if (byte_size < (device->bloc_size - a_byte_offset))
    {
        a_last_byte_size = byte_size;
        a_block_number = 0;
    }
    // general case
    else
    {
        a_last_byte_size = (byte_size - (device->bloc_size - a_byte_offset)) % device->bloc_size;
        a_block_number = (byte_size - (device->bloc_size - a_byte_offset)) >> device->bloc_size_bit ;
    }
    *olast_byte_size = a_last_byte_size;
    *oblock_number = a_block_number;
    *obyte_offset = a_byte_offset;
    *oblock_offset = a_block_offset;
}



