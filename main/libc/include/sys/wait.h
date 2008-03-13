#ifndef __SYS_WAIT_BARBUX_LIBC_HEADER_
#define __SYS_WAIT_BARBUX_LIBC_HEADER_

#include <btypes.h>
#include <bits/waitstatus.h>
#include <bits/waitflags.h>
#include <sys/resource.h>
#include <bits/siginfo.h>

typedef enum
{
  P_ALL,        /* Wait for any child.  */
  P_PID,        /* Wait for specified process.  */
  P_PGID        /* Wait for members of process group.  */
} idtype_t;


pid_t wait(int *status);
pid_t waitpid(pid_t pid, int *status, int options);
int waitid(idtype_t idtype, id_t id, siginfo_t *infop, int options);

#endif
