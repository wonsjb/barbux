#ifndef __PWD_BARBUX_LIBC_HEADER_
#define __PWD_BARBUX_LIBC_HEADER_

#include <btypes.h>


/* The passwd structure.  */
struct passwd
{
  char *pw_name;        /* Username.  */
  char *pw_passwd;      /* Password.  */
  uid_t pw_uid;         /* User ID.  */
  gid_t pw_gid;         /* Group ID.  */
  char *pw_gecos;       /* Real name.  */
  char *pw_dir;         /* Home directory.  */
  char *pw_shell;       /* Shell program.  */
};


#endif
