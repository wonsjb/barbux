#ifndef __STDIO_BARBUX_LIBC_HEADER_
#define __STDIO_BARBUX_LIBC_HEADER_

#include <btypes.h>
#include <dirent.h>

typedef struct _IO_FILE FILE;

/* Standard streams.  */
extern struct _IO_FILE *stdin;      /* Standard input stream.  */
extern struct _IO_FILE *stdout;     /* Standard output stream.  */
extern struct _IO_FILE *stderr;     /* Standard error output stream.  */
/* C89/C99 say they're macros.  Make them happy.  */
#define stdin stdin
#define stdout stdout
#define stderr stderr

/* Values for the WHENCE argument to lseek.  */
#define SEEK_SET   0   /* Seek from beginning of file.  */
#define SEEK_CUR   1   /* Seek from current position.  */
#define SEEK_END   2   /* Seek from end of file.  */

/* The possibilities for the third argument to `setvbuf'.  */
#define _IOFBF 0        /* Fully buffered.  */
#define _IOLBF 1        /* Line buffered.  */
#define _IONBF 2        /* No buffering.  */


/* End of file character.
 *    Some things throughout the library rely on this being -1.  */
#ifndef EOF
# define EOF (-1)
#endif

#define _IO_BUFSIZ 8192

/* Default buffer size.  */
#ifndef BUFSIZ
# define BUFSIZ _IO_BUFSIZ
#endif


typedef int fpos_t;

#include <stdarg.h>


void clearerr(FILE *stream);
int fclose(FILE *fp);
int feof(FILE *stream);
int ferror(FILE *stream);
int fflush(FILE *stream);
int fgetc(FILE *stream);
int fgetpos(FILE *stream, fpos_t *pos);
char *fgets(char *s, int size, FILE *stream);
FILE *fopen(const char *path, const char *mode);
int fprintf(FILE *stream, const char *format, ...);
int fputc(int c, FILE *stream);
int fputs(const char *s, FILE *stream);
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
FILE *freopen(const char *path, const char *mode, FILE *stream);
int fscanf(FILE *stream, const char *format, ...);
int fseek(FILE *stream, long offset, int whence);
int fsetpos(FILE *stream, fpos_t *pos);
long ftell(FILE *stream);
int fgetc(FILE *stream);
int getchar(void);
char *fgets(char *s, int size, FILE *stream);
void perror(const char *s);
int printf(const char *format, ...);
int fputc(int c, FILE *stream);
int putchar(int c);
int fputs(const char *s, FILE *stream);
void rewind(FILE *stream);
int scanf(const char *format, ...);
void setbuf(FILE *stream, char *buf);
int setvbuf(FILE *stream, char *buf, int mode , size_t size);
int sprintf(char *str, const char *format, ...);
int sscanf(const char *str, const char *format, ...);
char *tmpnam(char *s);
int ungetc(int c, FILE *stream);
int vfprintf(FILE *stream, const char *format, va_list ap);
int vprintf(const char *format, va_list ap);
int vsprintf(char *str, const char *format, va_list ap);
char *ctermid(char *s);
FILE *fdopen(int fildes, const char *mode);
int fileno(FILE *stream);
int getw(FILE *stream);
int pclose(FILE *stream);
FILE *popen(const char *command, const char *type);
int putw(int w, FILE *stream);
char *tempnam(const char *dir, const char *pfx);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
FILE *tmpfile (void);
int mkfifo(const char *pathname, mode_t mode);
#endif
