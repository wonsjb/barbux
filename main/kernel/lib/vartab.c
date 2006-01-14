/* Tableaux dynamiques */

#include<vartab.h>
#include<mem.h>
#include<stdio.h>
#include<kalloc.h>
#include<string.h>

vartab_t get_new_tab(int size, int cellsize, int increment)
{
    if(size<0) return NULL;
    if(cellsize<=0) return NULL;
    if(increment<=0) return NULL;
    
    vartab_t ret = (vartab_t) kalloc(sizeof(struct var_tab));
    ret->size = size;
    ret->cellsize = cellsize;
    ret->increment=increment;
    ret->occuped = 0;
    ret->data = kalloc(size * cellsize);
    return ret;
}

static void increment_tab_n(vartab_t tab,int n)
{
    if(tab->occuped + n > tab->size)
    {	
	int old_taille = tab->size;
	while(tab->occuped + n > tab->size)
	{
	    if(tab->increment==0)
	    {
		tab->size*=2;
	    } else
	    {
		tab->size+=tab->increment;
	    }
	}
	void * newdata = kalloc(tab->size * tab->cellsize);
	memcpy(newdata,tab->data,old_taille*tab->cellsize);
	kfree(tab->data);
	tab->data = newdata;
	tab->occuped+=n;
    } else
    {
	tab->occuped+=n;
    }
}

int add_to_tab(vartab_t tab, void * data)
{
    increment_tab_n(tab,1);
    memcpy((tab->occuped-1)*tab->cellsize + tab->data, data, tab->cellsize);
    return tab->occuped-1;
}
    
int remove_from_tab(vartab_t tab, int position)
{
    if (position<0) return -1;
    if (position > tab->occuped-1) return -1;
    memcpy(position * tab->cellsize + tab->data,(position+1) * tab->cellsize + tab->data,tab->occuped-position-1);
   
    return 0;
}

int add_to_tab_at(vartab_t tab, void * data, int at)
{
    if (at<0) return -1;
    if (at > tab->occuped-1) return -1;
    increment_tab_n(tab,1);
    memcpy((at+1) * tab->cellsize + tab->data,at * tab->cellsize + tab->data,tab->occuped - at);
    return 0;
}

int replace_in_tab_at(vartab_t tab, void * data, int at)
{
    if (at<0) return -1;
    if (at > tab->occuped-1) return -1;
    memcpy(at*tab->cellsize + tab->data, data, tab->cellsize);
    return 0;
}

