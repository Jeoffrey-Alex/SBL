#ifndef __CMN_H
#define __CMN_H

#include <stdint.h>
#include <stddef.h>

typedef unsigned char  uint8;
typedef unsigned short uint16;
typedef unsigned int   uint32;
typedef unsigned long  long uint64;

typedef signed   char  sint8;
typedef signed   short sint16;
typedef signed   int   sint32;
typedef signed   long  long sint64;
typedef unsigned char  boolean;
typedef uint8 Std_ReturnType;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long      ulong;
typedef unsigned long long u64;

typedef signed char i8;
typedef signed short i16;
typedef signed int i32;
typedef signed long long i64;

typedef u32  size_t;
typedef u32  uintptr_t;

typedef u64  __le64;
typedef u32  __le32;
typedef u16  __le16;

#define STD_ON      0x01
#define STD_OFF     0x00
#define UNUSED(x)	(void)x

#define BITS_PER_INT				32	/*64-bit CPU, sizeof(int)=4 */
#define BITS_PER_LONG				64	/*64-bit CPU, sizeof(long)=8 */

#define BIT(nr)						(1U << (nr))
#define BIT_UL(nr)					(1UL << (nr))
#define BIT_MASK(nr)				(1U << ((nr) % BITS_PER_INT))
#define BIT_UL_MASK(nr)				(1UL << ((nr) % BITS_PER_LONG))
#define BIT_UL_WORD(nr)				((nr) / BITS_PER_LONG)
#define BITS_PER_BYTE				8

#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
/*
 * Create a contiguous bitmask starting at bit position @l and ending at
 * position @h. For example
 * GENMASK_UL(39, 21) gives us the 64bit vector 0x000000ffffe00000.
 */
#define GENMASK(h, l) \
	(((~0U) << (l)) & (~0U >> (BITS_PER_INT - 1 - (h))))

#define GENMASK_ULL(h, l) \
	(((~0ULL) << (l)) & (~0ULL >> (BITS_PER_LONG - 1 - (h))))

#define uswap_16(x) \
	((((x) & 0xff00) >> 8) | \
	 (((x) & 0x00ff) << 8))
#define uswap_32(x) \
	((((x) & 0xff000000) >> 24) | \
	 (((x) & 0x00ff0000) >>  8) | \
	 (((x) & 0x0000ff00) <<  8) | \
	 (((x) & 0x000000ff) << 24))
#define _uswap_64(x, sfx) \
	((((x) & 0xff00000000000000##sfx) >> 56) | \
	 (((x) & 0x00ff000000000000##sfx) >> 40) | \
	 (((x) & 0x0000ff0000000000##sfx) >> 24) | \
	 (((x) & 0x000000ff00000000##sfx) >>  8) | \
	 (((x) & 0x00000000ff000000##sfx) <<  8) | \
	 (((x) & 0x0000000000ff0000##sfx) << 24) | \
	 (((x) & 0x000000000000ff00##sfx) << 40) | \
	 (((x) & 0x00000000000000ff##sfx) << 56))
# define uswap_64(x) _uswap_64(x, ull)

# define cpu_to_le16(x)		(x)
# define cpu_to_le32(x)		(x)
# define cpu_to_le64(x)		(x)
# define le16_to_cpu(x)		(x)
# define le32_to_cpu(x)		(x)
# define le64_to_cpu(x)		(x)
# define cpu_to_be16(x)		uswap_16(x)
# define cpu_to_be32(x)		uswap_32(x)
# define cpu_to_be64(x)		uswap_64(x)
# define be16_to_cpu(x)		uswap_16(x)
# define be32_to_cpu(x)		uswap_32(x)
# define be64_to_cpu(x)		uswap_64(x)

#define	EPERM		 1	/* Operation not permitted */
#define	ENOENT		 2	/* No such file or directory */
#define	ESRCH		 3	/* No such process */
#define	EINTR		 4	/* Interrupted system call */
#define	EIO		 	 5	/* I/O error */
#define	ENXIO		 6	/* No such device or address */
#define	E2BIG		 7	/* Argument list too long */
#define	ENOEXEC		 8	/* Exec format error */
#define	EBADF		 9	/* Bad file number */
#define	ECHILD		10	/* No child processes */
#define	EAGAIN		11	/* Try again */
#define	ENOMEM		12	/* Out of memory */
#define	EACCES		13	/* Permission denied */
#define	EFAULT		14	/* Bad address */
#define	ENOTBLK		15	/* Block device required */
#define	EBUSY		16	/* Device or resource busy */
#define	EEXIST		17	/* File exists */
#define	EXDEV		18	/* Cross-device link */
#define	ENODEV		19	/* No such device */
#define	ENOTDIR		20	/* Not a directory */
#define	EISDIR		21	/* Is a directory */
#define	EINVAL		22	/* Invalid argument */
#define	ENFILE		23	/* File table overflow */
#define	EMFILE		24	/* Too many open files */
#define	ENOTTY		25	/* Not a typewriter */
#define	ETXTBSY		26	/* Text file busy */
#define	EFBIG		27	/* File too large */
#define	ENOSPC		28	/* No space left on device */
#define	ESPIPE		29	/* Illegal seek */
#define	EROFS		30	/* Read-only file system */
#define	EMLINK		31	/* Too many links */
#define	EPIPE		32	/* Broken pipe */
#define	EDOM		33	/* Math argument out of domain of func */
#define	ERANGE		34	/* Math result not representable */
#define	ENODATA		61	/* No data available */

#define E_OK      0x00
#define E_NOT_OK    0x01
#define NULL_PTR ((void *)0)
#define FALSE 0
#define TRUE 1

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

#define SZ_1				0x00000001
#define SZ_2				0x00000002
#define SZ_4				0x00000004
#define SZ_8				0x00000008
#define SZ_16				0x00000010
#define SZ_32				0x00000020
#define SZ_64				0x00000040
#define SZ_128				0x00000080
#define SZ_256				0x00000100
#define SZ_512				0x00000200

#define SZ_1K				0x00000400
#define SZ_2K				0x00000800
#define SZ_4K				0x00001000
#define SZ_8K				0x00002000
#define SZ_16K				0x00004000
#define SZ_32K				0x00008000
#define SZ_64K				0x00010000
#define SZ_128K				0x00020000
#define SZ_256K				0x00040000
#define SZ_512K				0x00080000

#define SZ_1M				0x00100000
#define SZ_2M				0x00200000
#define SZ_3M				0x00300000
#define SZ_4M				0x00400000
#define SZ_5M				0x00500000
#define SZ_6M				0x00600000
#define SZ_7M				0x00700000
#define SZ_8M				0x00800000
#define SZ_9M				0x00900000
#define SZ_10M				0x00a00000
#define SZ_11M				0x00b00000
#define SZ_12M				0x00c00000
#define SZ_13M				0x00d00000
#define SZ_14M				0x00e00000
#define SZ_15M				0x00f00000
#define SZ_16M				0x01000000
#define SZ_32M				0x02000000
#define SZ_64M				0x04000000
#define SZ_128M				0x08000000
#define SZ_256M				0x10000000
#define SZ_512M				0x20000000

#define SZ_1G				0x40000000
#define SZ_2G				0x80000000

static inline int ffs32(uint32_t x) {
    int result;
    if (x == 0) {
        return 0;
    }

    __asm__("rbit %0, %1\n\t"
            "clz %0, %0"
            : "=r" (result)
            : "r" (x));

    return result + 1;
}

static inline int fls32(uint32_t x) {
    int result;
    if (x == 0) {
        return 0;
    }

    __asm__("clz %0, %1" : "=r" (result) : "r" (x));

    return 32 - result;
}

static inline int ffs64(uint64_t x) {
    int result;
    if (x == 0) {
        return 0;
    }
    uint32_t lo = (uint32_t)x;
    uint32_t hi = (uint32_t)(x >> 32);

    if (lo) {
        __asm__("rbit %0, %1\n\t"
                "clz %0, %0"
                : "=r" (result)
                : "r" (lo));
        return result + 1;
    } else {
        __asm__("rbit %0, %1\n\t"
                "clz %0, %0"
                : "=r" (result)
                : "r" (hi));
        return result + 33;
    }
}

static inline int fls64(uint64_t x) {
    int result;
    if (x == 0) {
        return 0;
    }
    uint32_t hi = (uint32_t)(x >> 32);
    uint32_t lo = (uint32_t)x;

    if (hi) {
        __asm__("clz %0, %1" : "=r" (result) : "r" (hi));
        return 32 - result + 32;
    } else {
        __asm__("clz %0, %1" : "=r" (result) : "r" (lo));
        return 32 - result;
    }
}

static inline u8 readb(u32 addr)
{
	return *(const volatile u8 *)addr;
}

static inline u16 readw(u32 addr)
{
	return *(const volatile u16 *)addr;
}

static inline u32 readl(u32 addr)
{
	return *(const volatile u32 *)addr;
}

static inline void writeb(u8 value, u32 addr)
{
	*(volatile u8 *)addr = value;
}

static inline void writew(u16 value, u32 addr)
{
	*(volatile u16 *)addr = value;
}

static inline void writel(u32 value, u32 addr)
{
	*(volatile u32 *)addr = value;
}

void *ax_memset(void *start, u8 value, u32 len);
void *ax_memcpy(void *dest, const void *src, u32 count);
int ax_memcmp(const void * cs,const void * ct,size_t count);
u32 ax_strlen(const char *s);

void * memcpy(void *dest, const void *src, size_t count);
void * memset(void * s,int c,size_t count);

char * strcpy(char * dest,const char *src);
char * strncpy(char * dest,const char *src,size_t count);
int strcmp(const char * cs,const char * ct);
int strncmp(const char * cs,const char * ct,size_t count);
char * strchr(const char * s, int c);
char * strcat(char * dest, const char * src);
char * strsep(char **s, const char *ct);

int dma_memcpy(u64 dst, u64 src, u32 size);
int dma_memset(u64 dst, u64 value, u32 size);



/*********************** support for crc32 and ustrtoull ***********************************************************/
#define _U	0x01	/* upper */
#define _L	0x02	/* lower */
#define _D	0x04	/* digit */
#define _C	0x08	/* cntrl */
#define _P	0x10	/* punct */
#define _S	0x20	/* white space (space/lf/tab) */
#define _X	0x40	/* hex digit */
#define _SP	0x80	/* hard space (0x20) */

extern const unsigned char _ctype[];

#define __ismask(x) (_ctype[(int)(unsigned char)(x)])

#define isalnum(c)	((__ismask(c)&(_U|_L|_D)) != 0)
#define isalpha(c)	((__ismask(c)&(_U|_L)) != 0)
#define iscntrl(c)	((__ismask(c)&(_C)) != 0)
#define isdigit(c)	((__ismask(c)&(_D)) != 0)
#define isgraph(c)	((__ismask(c)&(_P|_U|_L|_D)) != 0)
#define islower(c)	((__ismask(c)&(_L)) != 0)
#define isprint(c)	((__ismask(c)&(_P|_U|_L|_D|_SP)) != 0)
#define ispunct(c)	((__ismask(c)&(_P)) != 0)
#define isspace(c)	((__ismask(c)&(_S)) != 0)
#define isupper(c)	((__ismask(c)&(_U)) != 0)
#define isxdigit(c)	((__ismask(c)&(_D|_X)) != 0)


u32 crc32(u32 crc, const u8 *p, u32 len);

u64 ustrtoull(const char *cp, char **endp, unsigned int base);

unsigned long long simple_strtoull(const char *cp, char **endp, unsigned int base);

#endif
