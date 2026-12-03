#ifndef __SIGNAL_BARBUX_LIBC_HEADER_
#define __SIGNAL_BARBUX_LIBC_HEADER_

#include <bits/types.h>
#include <bits/signum.h>
#include <bits/sigset.h>
#include <bits/siginfo.h>

typedef void (*__sighandler_t) (int);

#include <bits/sigaction.h>

typedef __sigset_t sigset_t;
typedef __sig_atomic_t sig_atomic_t;
int raise(int sig);

int sigemptyset(sigset_t *set);
int sigfillset(sigset_t *set);
int sigaddset(sigset_t *set, int signum);
int sigdelset(sigset_t *set, int signum);
int sigismember(const sigset_t *set, int signum);

int sigprocmask(int how, const sigset_t *set, sigset_t *oldset);

#endif
