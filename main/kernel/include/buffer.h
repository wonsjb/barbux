/* $Id: buffer.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */

struct buffer_head {
        char * b_data;                  /* pointer to data block (1024 bytes) */
        unsigned short b_dev;           /* device (0 = free) */
        unsigned short b_blocknr;       /* block number */
        unsigned char b_uptodate;
        unsigned char b_dirt;           /* 0-clean,1-dirty */
        unsigned char b_count;          /* users using this block */
        unsigned char b_lock;           /* 0 - ok, 1 -locked */
        struct process * b_wait;
        struct buffer_head * b_prev;
        struct buffer_head * b_next;
        struct buffer_head * b_prev_free;
        struct buffer_head * b_next_free;
};

#define NR_HASH 307
