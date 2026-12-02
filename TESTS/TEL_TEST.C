/* Host-only test; no DOS tools or hardware needed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char tx[4096],out[4096];static unsigned nt,no,tests;static int failtx,failout;
static int tc_send(const void*p,unsigned n){if(failtx)return -1;assert(nt+n<=sizeof(tx));memcpy(tx+nt,p,n);nt+=n;return 0;}
static int tc_output(unsigned char c){if(failout)return -1;assert(no<sizeof(out));out[no++]=c;return 0;}
#include "../SOURCE/DOS/LL/TELCORE.H"
#define CHECK(x) do {assert(x);++tests;} while(0)
static void reset(void){nt=no=0;failtx=failout=0;}
static void feed(TelState*t,const unsigned char*p,unsigned n){while(n--)assert(!tc_feed(t,*p++));}
static void gf(GopherState*g,const char*p){while(*p)assert(!gc_feed(g,(unsigned char)*p++));}
int main(void){TelState t={0};GopherState g={1,0,0};unsigned char b[]={255,251,1,255,251,1,255,252,1,255,253,3,255,254,3};
 reset();feed(&t,b,3);CHECK(t.remote_echo&&nt==3&&tx[1]==253&&tx[2]==1);feed(&t,b+3,3);CHECK(nt==3);feed(&t,b+6,3);CHECK(!t.remote_echo&&nt==6&&tx[4]==254);feed(&t,b+9,3);CHECK(t.local_sga&&nt==9&&tx[7]==251);feed(&t,b+12,3);CHECK(!t.local_sga&&nt==12&&tx[10]==252);
 reset();feed(&t,(const unsigned char*)"\377\375\030\377\373\000",6);CHECK(nt==6&&tx[1]==252&&tx[2]==24&&tx[4]==254&&tx[5]==0);
 reset();feed(&t,(const unsigned char*)"\377\373\003",3);CHECK(t.remote_sga&&nt==3&&tx[1]==253);feed(&t,(const unsigned char*)"\377\374\003",3);CHECK(!t.remote_sga&&nt==6&&tx[4]==254);
 reset();feed(&t,(const unsigned char*)"a\377\377b\r\000c\r\n",9);CHECK(no==7&&!memcmp(out,"a\377b\rc\r\n",7));
 reset();feed(&t,(const unsigned char*)"\377\372\030\001\377\377\002\377\360x",10);CHECK(no==1&&out[0]=='x'&&t.state==0&&nt==0);
 reset();CHECK(!tc_key(&t,13)&&nt==2&&!memcmp(tx,"\r\n",2)&&no==2&&!memcmp(out,"\r\n",2));reset();CHECK(!tc_key(&t,255)&&nt==2&&tx[0]==255&&tx[1]==255&&no==1);
 reset();t.remote_echo=1;CHECK(!tc_key(&t,'a')&&nt==1&&no==0);failtx=1;CHECK(tc_key(&t,'x')==-1);reset();failout=1;CHECK(tc_feed(&t,'x')==-1);reset();failtx=1;CHECK(!tc_feed(&t,255)&&!tc_feed(&t,253)&&tc_feed(&t,24)==-1);
 reset();gf(&g,"0text\t/path\thost\t70\r\n..dot\r\n.\r");CHECK(!g.done&&g.dot==2);gf(&g,"\nignored");CHECK(g.done&&no==strlen("0text\t/path\thost\t70\r\n.dot\r\n")&&!memcmp(out,"0text\t/path\thost\t70\r\n.dot\r\n",no));
 reset();g.start=1;g.dot=g.done=0;gf(&g,".\r\n");CHECK(g.done&&no==0);reset();g.start=1;g.dot=g.done=0;gf(&g,"..\r\n.abc\r\n");CHECK(!g.done&&no==9&&!memcmp(out,".\r\n.abc\r\n",9));
 reset();g.start=1;g.dot=g.done=0;gf(&g,".\rx");CHECK(no==3&&!memcmp(out,".\rx",3));failout=1;CHECK(gc_feed(&g,'y')==-1);
 CHECK(gc_selector("")&&gc_selector("/a/b"));CHECK(!gc_selector("/a\r\nb"));CHECK(!gc_selector("a\tb"));CHECK(gc_filename("TEST.TXT")&&gc_filename("12345678.123")&&gc_filename("a"));CHECK(!gc_filename("CON.TXT")&&!gc_filename("nul")&&!gc_filename("LPT1.TXT")&&!gc_filename("COM2")&&!gc_filename("PRN")&&!gc_filename("AUX"));CHECK(!gc_filename("..")&&!gc_filename("A/B")&&!gc_filename("A\\B")&&!gc_filename("123456789.TXT")&&!gc_filename("A.ABCD")&&!gc_filename("A."));reset();t.terminal=1;t.state=0;feed(&t,(const unsigned char*)"\377\375\030",3);CHECK(t.ttype&&nt==3&&tx[1]==251);reset();feed(&t,(const unsigned char*)"\377\372\030\001\377\360",6);CHECK(nt==10&&!memcmp(tx,"\377\372\030\000ANSI\377\360",10));reset();feed(&t,(const unsigned char*)"\377\375\037",3);CHECK(t.naws&&nt==12&&tx[1]==251&&tx[7]==80&&tx[9]==25);reset();feed(&t,(const unsigned char*)"\377\376\030",3);CHECK(!t.ttype&&nt==3&&tx[1]==252);printf("%u protocol/validation assertions PASS\n",tests);return 0;}
