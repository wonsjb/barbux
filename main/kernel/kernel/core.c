
#include <core.h>
#include <string.h>
#include <console.h>

extern struct core_driver core_drivers_beg[];
extern struct core_driver core_drivers_end[];

static struct core_driver * first_core;

void init_all_core_drivers()
{

    struct core_driver * core_driver_iter;
	
	// then init every drivers with default values
	for (core_driver_iter = core_drivers_beg; core_driver_iter < core_drivers_end; ++core_driver_iter)
	{
		core_driver_iter->state = not_init_e;
		core_driver_iter->usage_nb = 0;
	}

	// relaxation algorithm, loop while something is done
	int done = 0;
	do
	{
		for (core_driver_iter = core_drivers_beg; core_driver_iter < core_drivers_end; ++core_driver_iter)
		{
			if (core_driver_iter->state != not_init_e) continue;

			const char ** deps = core_driver_iter->deps;
			// for all dependences
			for(; *deps!=NULL; ++deps)
			{
				// we get the driver
				struct core_driver * core_driver_iter2;
				for (core_driver_iter2 = core_drivers_beg; core_driver_iter2 < core_drivers_end; ++core_driver_iter2)
				{
					if (!strcmp(core_driver_iter2->name,*deps))
					{
						// we got it
						break;
					}
				}
				if(core_driver_iter2 == core_drivers_end)
				{
					// arg ...
					// this dependence is not found
					printk("Error : core driver %s depends on %s which does not exist\n", core_driver_iter->name, *deps);
					
					core_driver_iter->state = failed_e;
					break;
				}
				if ( core_driver_iter2->state == failed_e ) 
				{
					printk("Error : core driver %s depends on %s which has failed\n", core_driver_iter->name, *deps);

					core_driver_iter->state = failed_e;
					break;
				}
				if ( core_driver_iter2->state == not_init_e)
				{
					// a dependences is still missing, we give up
					break;
				}
			}
			if(*deps==NULL)
			{
				// YES !!! all the dependences exist and are loaded
				printk("Trying to init driver %s\n",core_driver_iter->name);
				int res = core_driver_iter->init(core_driver_iter);
				if (res == 0)
				{
					// Yes, this one is loaded now !!!
					core_driver_iter->state = succes_e;
					done = 1;
					printk("Driver %s successfully loaded\n",core_driver_iter->name);
				}
				else
				{
					printk("Driver %s init failed (returned %d)\n",core_driver_iter->name,res);
					core_driver_iter->state = failed_e;
				}
			}
		}
	}
	while ( done );
	

	// At the end, just chain the drivers
    struct core_driver ** core_driver_filler = &first_core;
    first_core = NULL;
    for (core_driver_iter = core_drivers_beg; core_driver_iter < core_drivers_end; ++core_driver_iter)
    {
        *core_driver_filler = core_driver_iter;
        core_driver_filler = &(core_driver_iter->next);
        *core_driver_filler = NULL;
    }
	
}

struct core_driver * core_first_core_driver()
{
    return first_core;
}

struct core_driver * get_next_core_driver(struct core_driver *driver)
{
    if(!driver) return NULL;
    return driver->next;
}

struct core_driver * get_core_driver_by_name(const char * name)
{
    struct core_driver * acore = first_core;
    while(acore!=NULL)
    {
        if (!strncmp(name,acore->name,255))
        {
            return acore;
        }
		acore = acore->next;
    }
    return NULL;
}


