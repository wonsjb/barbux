/* $Id: list.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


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


#endif
