/* $Id: sched.h,v 1.3 2006/11/11 16:50:43 rmp91 Exp $ */

#ifndef _SCHED_H_

/* PIT frequency */
#define HZ 100
/* Set to 1 when we need to reschedule before returning to user */
extern int reschedule;
/* Force a reschedule NOW! */
void kschedule(void);

#endif  /* _SCHED_H_ */
