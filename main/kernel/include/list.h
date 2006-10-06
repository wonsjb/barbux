/* $Id: list.h,v 1.4 2006/10/06 22:52:17 rmp91 Exp $ */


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

#define LIST_INIT(h)		(h)->prev = (h)->next = NULL
#define LIST_EMPTY(h)		((h)->next == NULL)
#define LIST_HEAD(h)		((h)->next)
#define LIST_TAIL(h)		((h)->prev)

#define LIST_INSERT_HEAD(h, e)	do {				\
				(e)->prev = NULL;		\
				(e)->next = (h)->next;		\
				if (!LIST_EMPTY(h))			\
					(h)->next->prev = e;	\
				else				\
					(h)->prev = e;		\
				(h)->next = e;			\
				} while(0)

#define LIST_INSERT_TAIL(h,e)	do {				\
				(e)->prev = (h)->prev;		\
				(e)->next = NULL;		\
				if (!LIST_EMPTY(h))		\
					(h)->prev->next = e;	\
				else				\
					(h)->next = e;		\
				(h)->prev = e;			\
				} while(0)

#define LIST_REMOVE(h,e)	do {					\
				if ((e)->next)				\
					(e)->next->prev = (e)->prev;	\
				else					\
					(h)->prev = (e)->prev;		\
				if ((e)->prev)				\
					(e)->prev->next = (e)->next;	\
				else					\
					(h)->next = (e)->next;		\
				} while(0)

#define LIST_FOREACH(h,e)	for((e) = (h)->next; (e); (e) = (e)->next)

#define LIST_MOVE_HEAD(h, h2)	do {						\
				if (!LIST_EMPTY(h))				\
				{						\
					(h)->prev->next = (h2)->next;		\
					if (!LIST_EMPTY(h2))			\
						(h2)->next->prev = (h)->prev;	\
					else					\
						(h2)->prev = (h)->prev;		\
					(h2)->next = (h)->next;			\
				LIST_INIT(h);					\
				}						\
				} while(0)
	
#define LIST_MOVE_TAIL(h, h2)	do {						\
				if (!LIST_EMPTY(h))				\
				{						\
					(h)->next->prev = (h2)->prev;		\
					if (!LIST_EMPTY(h2))			\
						(h2)->prev->next = (h)->next;	\
					else					\
						(h2)->next = (h)->next;		\
					(h2)->prev = (h)->prev;			\
				LIST_INIT(h);					\
				}						\
				} while(0)

#endif
