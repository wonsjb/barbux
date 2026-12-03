#ifndef __SYS_RESOURCE_BARBUX_LIBC_HEADER_
#define __SYS_RESOURCE_BARBUX_LIBC_HEADER_

#include <bits/resource.h>

typedef int rlimit_resource_t;
typedef int rusage_who_t;
typedef int priority_which_t;
typedef int id_t;

/* Put the soft and hard limits for RESOURCE in *RLIMITS.
 *    Returns 0 if successful, -1 if not (and sets errno).  */
extern int getrlimit (rlimit_resource_t resource, struct rlimit *rlimits);
/* Set the soft and hard limits for RESOURCE to *RLIMITS.
   Only the super-user can increase hard limits.
   Return 0 if successful, -1 if not (and sets errno).  */
extern int setrlimit (rlimit_resource_t resource,const struct rlimit *rlimits);
/* Return resource usage information on process indicated by WHO
   and put it in *USAGE.  Returns 0 for success, -1 for failure.  */
extern int getrusage (rusage_who_t who, struct rusage *usage);

/* Return the highest priority of any process specified by WHICH and WHO
   (see above); if WHO is zero, the current process, process group, or user
   (as specified by WHO) is used.  A lower priority number means higher
   priority.  Priorities range from PRIO_MIN to PRIO_MAX (above).  */
extern int getpriority (priority_which_t which, id_t who);

/* Set the priority of all processes specified by WHICH and WHO (see above)
   to PRIO.  Returns 0 on success, -1 on errors.  */
extern int setpriority (priority_which_t which, id_t who, int prio);




#endif
