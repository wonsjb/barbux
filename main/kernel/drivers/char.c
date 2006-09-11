
#include <char.h>
#include <string.h>
#include <console.h>

extern struct char_driver char_drivers_beg[];
extern struct char_driver char_drivers_end[];

static struct char_driver * first_char;

void init_all_char_drivers()
{
	
    first_char = NULL;

    struct char_driver ** char_driver_filler = &first_char;
    struct char_driver * char_driver_iter;
    for (char_driver_iter = char_drivers_beg; char_driver_iter < char_drivers_end; ++char_driver_iter)
    {
        *char_driver_filler = char_driver_iter;
		printk("Will init char device %s\n",char_driver_iter->name);
        int res = char_driver_iter->init(char_driver_iter);
		if (res == 0)
		{
			printk("Char device %s init is OK\n",char_driver_iter->name);
		}
		else
		{
			printk("Char device %s init failed (return code = %d)\n",char_driver_iter->name,res);
		}
        char_driver_filler = &(char_driver_iter->next);
        *char_driver_filler = NULL;
    }
	
}

struct char_driver * get_first_char()
{
    return first_char;
}

struct char_driver * get_next_char_driver(struct char_driver *driver)
{
    if(!driver) return NULL;
    return driver->next;
}

struct char_driver * get_char_driver_by_name(const char * name)
{
    struct char_driver * achar = first_char;
    while(achar!=NULL)
    {
        if (!strncmp(name,achar->name,255))
        {
            return achar;
        }
		achar = achar->next;
    }
    return NULL;
}


