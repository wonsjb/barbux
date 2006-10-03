/* $Id: types.h,v 1.2 2006/10/03 22:52:55 barbux Exp $
 *
 * Machine dependent types definitions for i386
 *
 */

#ifndef _ASM_TYPES_H_
#define _ASM_TYPES_H_


typedef long off_t;

typedef char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;

typedef int dev_t;
typedef int ino_t;
typedef int mode_t;
typedef int nlink_t;
typedef int __uid_t;
typedef __uid_t uid_t;
typedef int __gid_t;
typedef __gid_t gid_t;
typedef int blksize_t;
typedef int blkcnt_t;
typedef int time_t;

typedef int err_t;

typedef uint32_t paddr_t;    /* physical address */
typedef uint32_t vaddr_t;    /* virtual address */

/* Byte-orders.  */
#define swap_bytes16(x)    \
({ \
   uint16_t _x = (x); \
   (uint16_t) ((_x << 8) | (_x >> 8)); \
})

#define swap_bytes32(x)    \
({ \
   uint32_t _x = (x); \
   (uint32_t) ((_x << 24) \
                    | ((_x & (uint32_t) 0xFF00UL) << 8) \
                    | ((_x & (uint32_t) 0xFF0000UL) >> 8) \
                    | (_x >> 24)); \
})

#define swap_bytes64(x)    \
({ \
   uint64_t _x = (x); \
   (uint64_t) ((_x << 56) \
                    | ((_x & (uint64_t) 0xFF00ULL) << 40) \
                    | ((_x & (uint64_t) 0xFF0000ULL) << 24) \
                    | ((_x & (uint64_t) 0xFF000000ULL) << 8) \
                    | ((_x & (uint64_t) 0xFF00000000ULL) >> 8) \
                    | ((_x & (uint64_t) 0xFF0000000000ULL) >> 24) \
                    | ((_x & (uint64_t) 0xFF000000000000ULL) >> 40) \
                    | (_x >> 56)); \
})

#ifdef CPU_WORDS_BIGENDIAN
# define cpu_to_le16(x)    swap_bytes16(x)
# define cpu_to_le32(x)    swap_bytes32(x)
# define cpu_to_le64(x)    swap_bytes64(x)
# define le_to_cpu16(x)    swap_bytes16(x)
# define le_to_cpu32(x)    swap_bytes32(x)
# define le_to_cpu64(x)    swap_bytes64(x)
# define cpu_to_be16(x)    ((uint16_t) (x))
# define cpu_to_be32(x)    ((uint32_t) (x))
# define cpu_to_be64(x)    ((uint64_t) (x))
# define be_to_cpu16(x)    ((uint16_t) (x))
# define be_to_cpu32(x)    ((uint32_t) (x))
# define be_to_cpu64(x)    ((uint64_t) (x))
#else /* ! WORDS_BIGENDIAN */
# define cpu_to_le16(x)    ((uint16_t) (x))
# define cpu_to_le32(x)    ((uint32_t) (x))
# define cpu_to_le64(x)    ((uint64_t) (x))
# define le_to_cpu16(x)    ((uint16_t) (x))
# define le_to_cpu32(x)    ((uint32_t) (x))
# define le_to_cpu64(x)    ((uint64_t) (x))
# define cpu_to_be16(x)    swap_bytes16(x)
#endif

#endif    /* _TYPES_H_ */

