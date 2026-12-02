/* Host tests for actual IRC parser / colour core, no DOS dependencies. */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../SOURCE/DOS/LL/IRCCORE.H"
static unsigned checks;
#define CHECK(x) do{++checks;assert(x);}while(0)
static int parsefmt(IrcFmt*f,const char*s,unsigned char*out){const unsigned char*p=(const unsigned char*)s;return irc_format(f,&p,out);}
int main(void){IrcRx r={{0},0,0,0};IrcMsg m;IrcFmt f;unsigned char c,v;const unsigned char*p;unsigned i;char msg[600];
 CHECK(irc_eq("[Nick]\\^","{nick}|~"));CHECK(!irc_eq("abc","abcd"));CHECK(irc_atom("#retro",30));CHECK(!irc_atom("a b",30));CHECK(!irc_atom("a,b",30));CHECK(!irc_atom("",30));
 strcpy(msg,":nick!u@h PRIVMSG #retro :hello world");CHECK(irc_parse(msg,&m));CHECK(!strcmp(m.prefix,"nick!u@h"));CHECK(!strcmp(m.verb,"PRIVMSG"));CHECK(m.argc==2);CHECK(!strcmp(m.arg[1],"hello world"));
 strcpy(msg,"@time=xyz :srv 353 nick = #retro :@one +two");CHECK(irc_parse(msg,&m));CHECK(m.argc==4);CHECK(!strcmp(m.arg[3],"@one +two"));
 strcpy(msg,"PING :server token");CHECK(irc_parse(msg,&m));CHECK(m.argc==1&&!strcmp(m.arg[0],"server token"));
 strcpy(msg,":badprefix");CHECK(!irc_parse(msg,&m));strcpy(msg,"CMD a b c d e f g h i j k l m n o p");CHECK(!irc_parse(msg,&m));
 CHECK(irc_byte(&r,'P')==0);CHECK(irc_byte(&r,'I')==0);CHECK(irc_byte(&r,'N')==0);CHECK(irc_byte(&r,'G')==0);CHECK(irc_byte(&r,13)==0);CHECK(irc_byte(&r,10)==1);CHECK(!strcmp(r.line,"PING"));
 for(i=0;i<510;i++)irc_byte(&r,'a');irc_byte(&r,13);CHECK(irc_byte(&r,10)==1);CHECK(strlen(r.line)==510);
 for(i=0;i<511;i++)irc_byte(&r,'a');irc_byte(&r,13);CHECK(irc_byte(&r,10)==-1);irc_byte(&r,'a');CHECK(irc_byte(&r,10)==-1);irc_byte(&r,'a');irc_byte(&r,0);irc_byte(&r,13);CHECK(irc_byte(&r,10)==-1);irc_byte(&r,'x');irc_byte(&r,13);CHECK(irc_byte(&r,10)==1);
 irc_reset(&f,0x1f);CHECK(irc_attr(&f)==0x1f);p=(const unsigned char*)"\00304,02X";CHECK(!irc_format(&f,&p,&c));CHECK(irc_attr(&f)==0x1c);CHECK(irc_format(&f,&p,&c)&&c=='X');
 p=(const unsigned char*)"\0034,hi";CHECK(!irc_format(&f,&p,&c));CHECK(*p==',');CHECK(irc_format(&f,&p,&c)&&c==',');
 p=(const unsigned char*)"\00399,99";CHECK(!irc_format(&f,&p,&c));CHECK(irc_attr(&f)==0x1f);CHECK(!*p);
 p=(const unsigned char*)"\00398";CHECK(!irc_format(&f,&p,&c));CHECK(f.fg<16);CHECK(!*p);
 irc_reset(&f,0x17);CHECK(!parsefmt(&f,"\002",&c));CHECK(irc_attr(&f)==0x1f);CHECK(!parsefmt(&f,"\026",&c));CHECK(irc_attr(&f)==0xf1);CHECK(!parsefmt(&f,"\017",&c));CHECK(irc_attr(&f)==0x17);
 CHECK(!parsefmt(&f,"\037",&c));CHECK(f.underline);CHECK(!parsefmt(&f,"\035",&c));CHECK(f.italic);CHECK(!parsefmt(&f,"\036",&c));CHECK(f.strike);CHECK(!parsefmt(&f,"\021",&c));CHECK(f.mono);CHECK(!parsefmt(&f,"\017",&c));CHECK(!f.underline&&!f.italic&&!f.strike&&!f.mono);
 p=(const unsigned char*)"\004FF5555,0000AA!";CHECK(!irc_format(&f,&p,&c));CHECK(irc_attr(&f)==0x1c);CHECK(irc_format(&f,&p,&c)&&c=='!');
 p=(const unsigned char*)"\004a";CHECK(!irc_format(&f,&p,&c));CHECK(*p=='a');CHECK(!irc_rgb((const unsigned char*)"",&v));
 CHECK(!parsefmt(&f,"\033",&c));CHECK(parsefmt(&f,"\t",&c)&&c==' ');CHECK(irc_wire_ok("PRIVMSG #retro :\00304red"));CHECK(!irc_wire_ok("PING\r\nQUIT"));memset(msg,'a',511);msg[511]=0;CHECK(!irc_wire_ok(msg));msg[510]=0;CHECK(irc_wire_ok(msg));
 printf("IRC parser / formatting: %u assertions PASS\n",checks);return 0;}
