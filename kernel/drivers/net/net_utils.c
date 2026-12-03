
#include <net.h>
#include <string.h>
#include <console.h>


extern struct network_driver net_drivers_beg[];
extern struct network_driver net_drivers_end[];

static struct network_driver * first_network;

void init_all_network_drivers()
{
	
    first_network = NULL;

    struct network_driver ** network_driver_filler = &first_network;
    struct network_driver * network_driver_iter;
    for (network_driver_iter = net_drivers_beg; network_driver_iter < net_drivers_end; ++network_driver_iter)
    {
        *network_driver_filler = network_driver_iter;
		printk("Will init network driver %s\n",network_driver_iter->name);
        int res = network_driver_iter->init(network_driver_iter);
        if (res == 0)
        {
            printk("Network driver %s init is OK\n",network_driver_iter->name);
        }
        else
        {
            printk("Network driver %s init failed (return code = %d)\n",network_driver_iter->name,res);
        }

        network_driver_filler = &(network_driver_iter->next);
        *network_driver_filler = NULL;
    }
	
}

struct network_driver * get_first_network()
{
    return first_network;
}

struct network_driver * get_next_network_driver(struct network_driver *driver)
{
    if(!driver) return NULL;
    return driver->next;
}

struct network_driver * get_network_driver_by_name(const char * name)
{
    struct network_driver * anetwork = first_network;
    while(anetwork!=NULL)
    {
        if (!strncmp(name,anetwork->name,255))
        {
            return anetwork;
        }
		anetwork = anetwork->next;
    }
    return NULL;
}
