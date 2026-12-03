/* Barbux variable size tabs header file */

#ifndef __BARBUX_VAR_TAB
#define __BARBUX_VAR_TAB

#include <mutex.h>

struct var_tab
{
    int size;
    int cellsize;
    int occuped;
    int increment; // 0 for a doubling style increment
    void * data;
};

typedef struct var_tab * vartab_t;

vartab_t get_new_tab(int size, int cellsize, int increment);

int add_to_tab(vartab_t tab, void * data);
int remove_from_tab(vartab_t tab, int position);

int add_to_tab_at(vartab_t tab, void * data, int at);
int replace_in_tab_at(vartab_t tab, void * data, int at);



#endif
