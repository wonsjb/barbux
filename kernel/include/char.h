#ifndef __CHAR_BARBUX_HEADER_FILE
#define __CHAR_BARBUX_HEADER_FILE
struct fichier;
typedef struct char_dev
{
	int param;
	int (*open)(struct fichier * fich, int type, struct char_dev * device);
} char_dev_t;

struct char_driver
{
    const char * name;
    int (*init)(struct char_driver*);
    int (*close)(struct char_driver*);
    char_dev_t (*get_device)(const char * param);
    struct char_driver * next;
};

void init_all_char_drivers();
struct char_driver * get_first_char_driver();
struct char_driver * get_next_char_driver(struct char_driver *);
struct char_driver * get_char_driver_by_name(const char * name);

#define __driver_char __attribute__ ((used,__section__(".driver.char")))

#endif

