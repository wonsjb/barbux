/* $Id: list.h,v 1.3 2004/07/17 21:51:00 rmp91 Exp $ */


#ifndef __BARBUX_LISTE_TEMPLATE_FILE
#define __BARBUX_LISTE_TEMPLATE_FILE

#define INIT_LIST(a) a=(void*) 0

#define ADD_TO_LIST(l,a) a->next=l;l=a

#define REMOVE_FROM_LIST(l,a,tmp,tmp2,ret) \
tmp=l;ret=-1;\
while(tmp!=(void*)0)\
{\
    if (tmp==a) \
    {\
	if(tmp2==(void*)0)\
        {\
            l = tmp->next;\
            ret = 0;\
	    break;\
        }\
        tmp2->next = tmp->next;\
        ret = 0;\
    }\
    tmp2=tmp;\
    tmp = tmp->next;\
}


struct list_head {
	struct list_head *prev;
	struct list_head *next;
};

int list_empty (struct list_head *);
int list_add (struct list_head *, struct list_head *);
int list_remove (struct list_head *);

#endif
