/* Focused Experiment 03 parser / form tests, host C89. */
#include "../../SOURCE/SHARED/LLWEB.H"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static LWRow got[32];static unsigned n,nlinks;static char refs[8][LW_URL];
static int emit(void *ctx,const LWRow *r){(void)ctx;assert(n<32);got[n++]=*r;return 1;}
static unsigned long linkfn(void *ctx,const char *s){(void)ctx;assert(nlinks<8);strcpy(refs[nlinks++],s);return nlinks;}
static void parse(const char *s){FILE*f=tmpfile();assert(f);n=nlinks=0;fputs(s,f);rewind(f);assert(lw_parse(f,emit,linkfn,0));fclose(f);}
int main(void){char s[500],url[LW_URL];unsigned i;parse("<HEAD>ignore</HEAD><P>One &AMP; two</P><A HREF='/x'>Go</A>");assert(n==3&&!strcmp(got[0].text,"One & two")&&got[2].link==1&&!strcmp(refs[0],"/x"));memset(s,'a',70);strcpy(s+70,"  abcdefghi  next");parse(s);assert(n==2&&strlen(got[0].text)==70&&!strcmp(got[1].text,"abcdefghi next"));
memset(s,'x',78);strcpy(s+78," next");parse(s);assert(n==2&&strlen(got[0].text)==78&&!strcmp(got[1].text,"next"));
memset(s,'x',180);s[180]=0;parse(s);assert(n==3&&strlen(got[0].text)==78&&strlen(got[1].text)==78&&strlen(got[2].text)==24);
parse("<p>  one\r\n two &amp; three </p><p>four</p>");assert(n==3&&!strcmp(got[0].text,"one two & three")&&!got[1].text[0]&&!got[1].link&&!got[1].style&&!strcmp(got[2].text,"four"));
parse("<div><p>First</p></div><div><p>Second&nbsp;part&#160;three&#xA0;four</p></div>");assert(n==3&&!strcmp(got[0].text,"First")&&!got[1].text[0]&&!strcmp(got[2].text,"Second part three four"));
parse("<div>First block</div><div>Second block</div>");assert(n==3&&!got[1].text[0]&&!strcmp(got[2].text,"Second block"));
parse("<h1>Title</h1><p>Body</p><h2>Next</h2><ul><li>One</li><li>Two</li></ul>");assert(n==8&&(got[0].style&LW_HEADING)&&!got[1].text[0]&&!strcmp(got[2].text,"Body")&&!got[3].text[0]&&(got[4].style&LW_HEADING)&&!got[5].text[0]&&!strcmp(got[6].text,"* One")&&!strcmp(got[7].text,"* Two"));
parse("first<br>second<br><br>third");assert(n==4&&!strcmp(got[0].text,"first")&&!strcmp(got[1].text,"second")&&!got[2].text[0]&&!strcmp(got[3].text,"third"));
parse("<p><a href='/test'>Link</a></p><p>Body</p>");assert(n==3&&got[0].link==1&&!got[1].link&&!got[1].style&&!got[1].text[0]&&!got[2].link);
strcpy(s,"<a href='/read.php?a=http://example.org/x&amp;b=2'>");i=(unsigned)strlen(s);memset(s+i,'z',70);strcpy(s+i+70," wordthatwraps</a>");parse(s);assert(n==2&&got[0].link==1&&got[1].link==1&&(got[1].style&LW_LINK));assert(!strcmp(refs[0],"/read.php?a=http://example.org/x&b=2"));
parse("<form method='GET' action='/'><input name='q' type='search'><input type='submit' value='Search'></form>");assert(n==2&&nlinks==1&&got[0].link==got[1].link&&(got[0].style&LW_FORM)&&!strcmp(refs[0],"/\nq"));
assert(lw_form_url("http://frogfind.com/","/","q","IBM XT & 8088+",url,sizeof url)&&!strcmp(url,"http://frogfind.com/?q=IBM+XT+%26+8088%2B"));
assert(lw_form_url("http://example.org/path?old=1","","q","a/b",url,sizeof url)&&!strcmp(url,"http://example.org/path?q=a%2Fb"));
assert(!lw_form_url("http://example.org/","/","q","abcdefghijk",url,15));
assert(lw_resolve("http://frogfind.com/?q=xt","/read.php?a=http://example.org/a/b&x=1",url,sizeof url)&&!strcmp(url,"http://frogfind.com/read.php?a=http://example.org/a/b&x=1"));
parse("* <a href='x'>xyWords: Text-Mode</a> [<a href='y'>link</a>] - Min: <b>8088</b>");assert(n==1&&!strcmp(got[0].text,"* xyWords: Text-Mode [link] - Min: 8088"));assert(lw_at(&got[0],2).link==1&&lw_at(&got[0],20).link==0&&lw_at(&got[0],22).link==2&&lw_at(&got[0],35).style&LW_BOLD);
parse("one <b>tw</b>o <i>three</i>");assert(n==1&&!strcmp(got[0].text,"one two three")&&(lw_at(&got[0],4).style&LW_BOLD)&&!(lw_at(&got[0],6).style&LW_BOLD)&&(lw_at(&got[0],8).style&LW_ITALIC));
parse("<form action='/' method='POST'><input type='text' name='q'><input type='submit'></form>");assert(nlinks==0);puts("WEB: PASS (paragraph gaps, headings, lists, BR, entities, wrap, whitespace, long tokens, link identity, GET forms, encoding, relative proxy links, POST rejection)");return 0;}
