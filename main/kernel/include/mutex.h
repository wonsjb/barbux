/* $Id: mutex.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __MUTEX_H
#define __MUTEX_H

#define LOCKED 0
#define UNLOCKED 1

#define FREE_BY_UNLOCK 1
#define FREE_BY_LOCK 2

struct filett_mutex
{
    struct process * tete;
    struct filett_mutex *corps;
};

struct _file_mutex
{
    struct filett_mutex *deb;
    struct filett_mutex *fin;
};

typedef struct filett_mutex filet_mutex;

/* déclaration: file ma_file */
typedef struct _file_mutex *file_mutex;


typedef struct mutex_struct 
{
    int sem;
    int state;
    file_mutex wait;
    int mode;
    void * free;
}* mutex_t;

int mutex_init(mutex_t * mutex,int state);
int mutex_destroy(mutex_t mutex);
int mutex_lock(mutex_t mutex);
int mutex_unlock(mutex_t mutex);
int mutex_wait(mutex_t mutex);
int mutex_try_lock(mutex_t mutex);

int mutex_remove(mutex_t mutex,struct process * p);

#endif

