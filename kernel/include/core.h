#ifndef __CORE_BARBUX_HEADER_FILE
#define __CORE_BARBUX_HEADER_FILE

typedef enum core_driver_state
{
	not_init_e,
	succes_e,
	failed_e
} core_driver_state_t;

struct core_driver
{
    const char * name;
	const char ** deps;
	int usage_nb;
    int (*init)(struct core_driver*);
    int (*close)(struct core_driver*);
	core_driver_state_t	state;
    struct core_driver * next;
};

void init_all_core_drivers();
struct core_driver * get_first_core_driver();
struct core_driver * get_next_core_driver(struct core_driver *);
struct core_driver * get_core_driver_by_name(const char * name);

#define __driver_core __attribute__ ((used,__section__(".driver.core")))

#endif


