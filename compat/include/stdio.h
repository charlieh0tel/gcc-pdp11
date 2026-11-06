/* ISO declarations over the native stdio. The structure and macros match native
   <stdio.h>, because libc shares them. */
#ifndef _COMPAT_STDIO_H_
#define _COMPAT_STDIO_H_

#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>

#define BUFSIZ 1024
#define EOF (-1)
#define FILENAME_MAX 256
#define FOPEN_MAX 20
#define L_tmpnam 32
#define TMP_MAX 26
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* A native stream. _cnt counts the characters left in the buffer at _ptr, and
   _flag holds the _IO bits below. */
typedef struct _iobuf {
  int _cnt;
  char *_ptr;
  char *_base;
  int _bufsiz;
  short _flag;
  char _file;
} FILE;

typedef long fpos_t;

extern FILE _iob[];

#define _IOFBF 0
#define _IOREAD 01
#define _IOWRT 02
#define _IONBF 04
#define _IOMYBUF 010
#define _IOEOF 020
#define _IOERR 040
#define _IOSTRG 0100
#define _IOLBF 0200
#define _IORW 0400

#define stdin (&_iob[0])
#define stdout (&_iob[1])
#define stderr (&_iob[2])

int _filbuf(FILE *);
int _flsbuf(int, FILE *);

#define getc(p) \
  (--(p)->_cnt >= 0 ? (int)(*(unsigned char *)(p)->_ptr++) : _filbuf(p))
#define getchar() getc(stdin)
#define putc(x, p)                                                       \
  (--(p)->_cnt >= 0                                                      \
       ? (int)(*(unsigned char *)(p)->_ptr++ = (x))                      \
       : (((p)->_flag & _IOLBF) && -(p)->_cnt < (p)->_bufsiz             \
              ? ((*(p)->_ptr = (x)) != '\n'                              \
                     ? (int)(*(unsigned char *)(p)->_ptr++)              \
                     : _flsbuf(*(unsigned char *)(p)->_ptr, p))          \
              : _flsbuf((unsigned char)(x), p)))
#define putchar(x) putc(x, stdout)
#define feof(p) (((p)->_flag & _IOEOF) != 0)
#define ferror(p) (((p)->_flag & _IOERR) != 0)
#define fileno(p) ((p)->_file)
#define clearerr(p) ((p)->_flag &= ~(_IOERR | _IOEOF))

/* Native fopen and freopen ignore '+' after 'b'. These accept all ISO modes. */
#define fopen __compat_fopen
#define freopen __compat_freopen
#define fdopen __compat_fdopen

FILE *fopen(const char *, const char *);
FILE *freopen(const char *, const char *, FILE *);
FILE *fdopen(int, const char *);
FILE *popen(const char *, const char *);
int pclose(FILE *);
int fclose(FILE *);
int fflush(FILE *);
void setbuf(FILE *, char *);
int setvbuf(FILE *, char *, int, size_t);
int setlinebuf(FILE *);
int fgetc(FILE *);
int fputc(int, FILE *);
char *fgets(char *, int, FILE *);
int fputs(const char *, FILE *);
int puts(const char *);
int ungetc(int, FILE *);
int (getc)(FILE *);
int (putc)(int, FILE *);
int (getchar)(void);
int (putchar)(int);
int (feof)(FILE *);
int (ferror)(FILE *);
int (fileno)(FILE *);
void (clearerr)(FILE *);
size_t fread(void *, size_t, size_t, FILE *);
size_t fwrite(const void *, size_t, size_t, FILE *);
int fseek(FILE *, long, int);
long ftell(FILE *);
void rewind(FILE *);
int fgetpos(FILE *, fpos_t *);
int fsetpos(FILE *, const fpos_t *);
void perror(const char *);
int remove(const char *);
int rename(const char *, const char *);
FILE *tmpfile(void);
char *tmpnam(char *);
int scanf(const char *, ...) __attribute__((format(scanf, 1, 2)));
int fscanf(FILE *, const char *, ...) __attribute__((format(scanf, 2, 3)));
int sscanf(const char *, const char *, ...)
    __attribute__((format(scanf, 2, 3)));
int printf(const char *, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *, const char *, ...) __attribute__((format(printf, 2, 3)));
int sprintf(char *, const char *, ...) __attribute__((format(printf, 2, 3)));
int snprintf(char *, size_t, const char *, ...)
    __attribute__((format(printf, 3, 4)));
int asprintf(char **, const char *, ...) __attribute__((format(printf, 2, 3)));
int vprintf(const char *, va_list);
int vfprintf(FILE *, const char *, va_list);
int vsprintf(char *, const char *, va_list);
int vsnprintf(char *, size_t, const char *, va_list);
int vasprintf(char **, const char *, va_list);
ssize_t getdelim(char **, size_t *, int, FILE *);
ssize_t getline(char **, size_t *, FILE *);

#endif
