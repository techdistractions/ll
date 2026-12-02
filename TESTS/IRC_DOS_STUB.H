#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#define __cdecl
#define LL_VERSION "0.0.30"
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned long u32;
static unsigned len(const char*s){return strlen(s);}static void cp(char*d,const char*s){strcpy(d,s);}static char upper(char c){return c>='a'&&c<='z'?c-32:c;}static int ieq(const char*a,const char*b){while(*a&&upper(*a)==upper(*b)){++a;++b;}return upper(*a)==upper(*b);}static int prefix(const char*a,const char*b){while(*b)if(upper(*a++)!=upper(*b++))return 0;return 1;}
static int number(const char*s,u16*p,unsigned b){char*e;unsigned long v=strtoul(s,&e,b);if(!*s||*e||v>65535)return 0;*p=v;return 1;}
static char host[254],*av[8];static unsigned ac;static u16 port,timeout=30,nictype;static int lld_extra;static char captured[600];static unsigned nsend,nclose;
static void args(void){}static int config(void){return 1;}static void setup(void){}static void say(const char*s){(void)s;}static int rs_hostname(const char*s){return *s&&strlen(s)<=253;}static int rs_open_socket(const char*s,u16 p,u16 t){(void)s;(void)p;(void)t;return 0;}static int net_open(void){return 0;}static int util_send(const void*p,unsigned n){memcpy(captured,p,n);captured[n]=0;nsend++;return 0;}static void util_close(void){nclose++;}static int util_stream_recv(void*p,unsigned n){(void)p;(void)n;return 0;}
/* Real temporary host files exercise the DOS-compatible persistence wrappers. */
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
static int op(const char*s){return open(s,O_RDONLY);}
static int rd(int f,void*p,unsigned n){return (int)read(f,p,n);}
static int test_fail_write;
static int wr(int f,const void*p,unsigned n){if(test_fail_write)return -1;return (int)write(f,p,n);}
static int cl(int f){return close(f);}
static int create(const char*s){return open(s,O_WRONLY|O_CREAT|O_EXCL,0600);}
static int logopen(const char*s){return open(s,O_RDWR);}
static int file_attr_status(const char*s){struct stat st;return stat(s,&st)==0?0:errno==ENOENT?2:5;}
static void del(const char*s){unlink(s);}
