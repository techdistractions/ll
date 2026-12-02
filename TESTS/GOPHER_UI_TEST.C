/* Mock DOS video and TCP around the actual browser integration. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned long u32;
static unsigned tests;
#define CHECK(x) do {assert(x);++tests;} while(0)
static char host[254],path[256];static u16 port,timeout=2;static u32 limit=100000;static u8 tel_rx[256];
static unsigned opened,closed,connected,readpos,keypos,writecalls,downloaded,deleted,created;
static char sent[8][256];static unsigned ports[8];static char hosts[8][254];
static char screen[25][81];
static const char*pages[]={"iWelcome\t\t(NULL)\t0\r\n1Directory\t/dir with space\tother.example\t7070\r\n7Search\t/find\troot.example\t70\r\n9Binary\t/bin\troot.example\t70\r\n.\r\n", "0Read text\t/text\tother.example\t7070\r\n.\r\n", "Hello world\r\n..dot\r\n.\r\n", "0Read text\t/text\tother.example\t7070\r\n.\r\n", "iWelcome\t\t(NULL)\t0\r\n1Directory\t/dir with space\tother.example\t7070\r\n7Search\t/find\troot.example\t70\r\n9Binary\t/bin\troot.example\t70\r\n.\r\n", "iResults\t\t(NULL)\t0\r\n.\r\n", "iWelcome\t\t(NULL)\t0\r\n1Directory\t/dir with space\tother.example\t7070\r\n7Search\t/find\troot.example\t70\r\n9Binary\t/bin\troot.example\t70\r\n.\r\n"};
static const unsigned keys[]={0x5000,13,13,8,8,0x5000,13,'a',' ','b',13,8,0x5000,13,'X','.','T','X','T',13,0x4400};
static unsigned tel_key(void){if(connected)return 0;assert(keypos<sizeof(keys)/sizeof(keys[0]));return keys[keypos++];}
static unsigned len(const char*s){return (unsigned)strlen(s);}static void cp(char*d,const char*s){strcpy(d,s);}static void setup(void){}
static int util_open(void){assert(opened<8);strcpy(hosts[opened],host);ports[opened]=port;opened++;connected=1;readpos=0;return 0;}
static int util_send(const void*p,unsigned n){assert(n<sizeof(sent[0]));memcpy(sent[opened-1],p,n);sent[opened-1][n]=0;return 0;}
static int util_stream_recv(void*p,unsigned n){unsigned i,sz;const char*s;assert(opened<=7);s=pages[opened-1];sz=(unsigned)strlen(s)-readpos;if(!sz)return -1;if(sz>13)sz=13;if(sz>n)sz=n;for(i=0;i<sz;i++)((char*)p)[i]=s[readpos++];return (int)sz;}
static void util_close(void){connected=0;closed++;}static u16 net_ticks(void){return 0;}
static int wr(int f,const void*p,unsigned n){(void)f;(void)p;return (int)n;}static void say(const char*s){(void)s;}
static int create(const char*s){assert(!strcmp(s,"X.TXT"));created++;return 5;}static int cl(int f){assert(f==5);return 0;}static void del(const char*s){(void)s;deleted++;}
static int gc_filename(const char*s){return !strcmp(s,"X.TXT");}static int gopher_session(int binary,const char*s,int fd){assert(binary&&fd==5&&!strcmp(s,"/bin"));downloaded++;return 0;}
static unsigned gp_mode(void){return 0x5003;}static unsigned gp_bda(unsigned n){(void)n;return 0;}
static void gp_video(unsigned seg,unsigned off,const char*s,unsigned n,unsigned a){assert(seg==0xb800&&off%160==0&&off/160<25&&n==80);(void)a;memcpy(screen[off/160],s,n);screen[off/160][80]=0;writecalls++;}
static void gp_cursor(unsigned page,unsigned pos){assert(!page&&(pos>>8)<25&&(pos&255)<80);}
#include "../SOURCE/DOS/LL/GOPHUI.H"
int main(void){CHECK(gp_browser("root.example","",70)==0);CHECK(opened==8&&closed==8&&keypos==sizeof(keys)/sizeof(keys[0]));CHECK(!strcmp(sent[0],"\r\n"));CHECK(!strcmp(hosts[1],"other.example")&&ports[1]==7070&&!strcmp(sent[1],"/dir with space\r\n"));CHECK(!strcmp(sent[2],"/text\r\n"));CHECK(!strcmp(sent[3],"/dir with space\r\n")&&!strcmp(sent[4],"\r\n"));CHECK(!strcmp(sent[5],"/find\ta b\r\n"));CHECK(!strcmp(sent[6],"\r\n"));CHECK(created==1&&downloaded==1&&!deleted);CHECK(writecalls>25&&strstr(screen[23],"Download complete"));printf("%u Gopher integrated UI/transport assertions PASS\n",tests);return 0;}
