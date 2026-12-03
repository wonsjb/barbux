
#include <fs.h>
#include <string.h>
#include <console.h>

extern struct fs_driver fs_drivers_beg[];
extern struct fs_driver fs_drivers_end[];

static struct fs_driver * first_fs;

void init_all_fs_drivers()
{

    first_fs = NULL;

    struct fs_driver ** fs_fdriver_filler = &first_fs; 
    struct fs_driver * fs_driver_iter;
    for (fs_driver_iter = fs_drivers_beg; fs_driver_iter < fs_drivers_end; ++fs_driver_iter)
    {
        *fs_fdriver_filler = fs_driver_iter;
        printk("Will init fs %s\n",fs_driver_iter->name);
        int res = fs_driver_iter->init(fs_driver_iter);
        if (res == 0)
        {
            printk("Fs %s init is OK\n",fs_driver_iter->name);
        }
        else
        {
            printk("Fs %s init failed (return code = %d)\n",fs_driver_iter->name,res);
        }
        fs_fdriver_filler = &(fs_driver_iter->next);
        *fs_fdriver_filler = NULL;
    }

}

struct fs_driver * get_first_fs()
{
    return first_fs;
}

struct fs_driver * get_next_fs(struct fs_driver *driver)
{
    if(!driver) return NULL;
    return driver->next;
}

struct fs_driver * get_fs_by_name(const char * name)
{
    struct fs_driver * afs = first_fs;
    while(afs!=NULL)
    {
        if (!strncmp(name,afs->name,255))
        {
            return afs;
        }
        afs = afs->next;
    }
    return NULL;
}


