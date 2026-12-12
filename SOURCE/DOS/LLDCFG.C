/* DOS 8086 console configuration editor; no networking dependencies. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <conio.h>
#include "../SHARED/LLVER.H"
#include "../SHARED/LLPROFILE.H"
static char doc[LP_MAX+2],nextdoc[LP_MAX+2],input[300],name[13],bak[13],tmp[13];
static void cfg_upper(char*s){for(;*s;s++)if(*s>='a'&&*s<='z')*s-=32;}
static int cfg_yes(void){return (input[0]=='Y'||input[0]=='y')&&!input[1];}
static int ask(const char*p){unsigned n;int c;fputs(p,stdout);fflush(stdout);if(!fgets(input,sizeof(input),stdin))return 0;n=strlen(input);if(n&&input[n-1]=='\n')input[--n]=0;else if(!feof(stdin)){while((c=getchar())!=EOF&&c!='\n'){}input[0]=0;return 1;}if(n&&input[n-1]=='\r')input[--n]=0;return 1;}
/* Twenty printed lines per page; keyboard-driven console. */
static int cfg_more(unsigned *rows){int c;if(*rows<20)return 1;
 fputs("-- More -- (Space page, Enter line, Esc stop)",stdout);fflush(stdout);
 do{c=getch();if(!c||c==224){(void)getch();c=0;}}while(c!=' '&&c!=13&&c!=27);
 fputs("\r                                            \r",stdout);*rows=(c==13?19:0);return c!=27;
}
static void cfg_show(const char *s){unsigned rows=0,col=0;while(*s){
 if(!col&&!cfg_more(&rows))return;
 if(*s=='\r'||*s=='\n'){if(*s=='\r'&&s[1]=='\n')s++;putchar('\n');rows++;col=0;s++;}
 else{putchar(*s++);if(++col==79){putchar('\n');rows++;col=0;}}}if(col)putchar('\n');}
static int exists(const char*p){FILE*f=fopen(p,"rb");if(!f)return 0;fclose(f);return 1;}
static int save(void){FILE*f;unsigned n=lp_len(doc),w;int closeok,old=exists(name);if(exists(tmp)){puts("Temporary file already exists; not overwritten.");return 0;}if(old&&exists(bak)){if(!ask("Replace prior .BAK backup? Y/N: ")||!cfg_yes())return 0;if(remove(bak))return 0;}
 f=fopen(tmp,"wb");if(!f)return 0;w=fwrite(doc,1,n,f);closeok=fclose(f)==0;if(w!=n||!closeok){remove(tmp);return 0;}if(old&&rename(name,bak)){remove(tmp);return 0;}if(rename(tmp,name)){if(old&&rename(bak,name))puts("Original remains in .BAK; restore it manually.");remove(tmp);return 0;}return 1;}
int main(int argc,char**argv){FILE*f;unsigned n,i,line;int sec,k;char *p,*v,*dot;const char*err;puts("Lite Link LLDCFG " LL_VERSION);if(argc>2||(argc==2&&lp_eq(argv[1],"/?"))){puts("LLDCFG [NAME.INI]  (default LL.INI in current directory)");puts("Open Watcom runtime source: Sybase Open Watcom Public License 1.0; see LICENSES/WATCOM.TXT.\r\nhttps://github.com/open-watcom/open-watcom-v2/tree/master/bld/clib\r\n");return argc>2?2:0;}lp_copy(name,"LL.INI");if(argc==2){n=lp_len(argv[1]);if(n<5||n>12||(argv[1][n-4]!='.'||(argv[1][n-3]!='I'&&argv[1][n-3]!='i')||(argv[1][n-2]!='N'&&argv[1][n-2]!='n')||(argv[1][n-1]!='I'&&argv[1][n-1]!='i')))return 2;lp_copy(name,argv[1]);cfg_upper(name);name[n-4]=0;if(!lp_name(name))return 2;name[n-4]='.';}n=lp_len(name)-4;lp_copy(tmp,name);lp_copy(bak,name);lp_copy(tmp+n,".TMP");lp_copy(bak+n,".BAK");
 f=fopen(name,"rb");if(f){n=fread(doc,1,LP_MAX+1,f);if(ferror(f)||n>LP_MAX||memchr(doc,0,n)){fclose(f);puts("Unreadable/oversized profile; no changes.");return 3;}fclose(f);doc[n]=0;err=lp_validate(doc,&line);if(err){printf("Existing profile: line %u: %s\n",line,err);puts("Edit manually or create a different named profile.");return 3;}}
 else{if(errno!=ENOENT){puts("Cannot open profile.");return 3;}if(!ask("New profile: 1 RS2WiFi, 2 PicoMEM, 3 NE2000, 4 3C509: ")||input[1]||input[0]<'1'||input[0]>'4')return 2;lp_copy(doc,lp_template(input[0]-'1'));}
 puts("Commands: SHOW, KEYS, SAVE, QUIT, or SECTION.KEY=VALUE (either case).");puts("Example: SHELL.HOST=192.168.1.8");for(;;){if(!ask("CFG> "))return 9;{char *u=input;while(*u&&*u!='='){if(*u>='a'&&*u<='z')*u-=32;u++;}}if(lp_eq(input,"QUIT"))return 9;if(lp_eq(input,"SHOW")){cfg_show(doc);continue;}if(lp_eq(input,"KEYS")){unsigned rows=0;for(i=0;i<LP_COUNT&&cfg_more(&rows);i++){printf("%s.%s\n",lp_sections[lp_fields[i].sec],lp_fields[i].key);rows++;}continue;}if(lp_eq(input,"SAVE")){err=lp_validate(doc,&line);if(err){printf("Line %u: %s\n",line,err);continue;}if(!ask("Save profile to disk? Y/N: ")||!cfg_yes())continue;if(!save()){puts("Save failed; check .BAK/.TMP.");return 6;}printf("Saved %s (%u bytes)\n",name,lp_len(doc));return 0;}
 p=input;dot=strchr(p,'.');v=strchr(p,'=');if(!dot||!v||dot>=v){puts("Expected SECTION.KEY=VALUE");continue;}*dot++=0;*v++=0;sec=lp_section(p);k=lp_find(sec,dot);if(k>=0&&(lp_fields[k].type==LPE||lp_fields[k].type==LPR||(sec==5&&lp_eq(dot,"DRIVE"))))cfg_upper(v);if(k<0||!lp_set(doc,nextdoc,(unsigned)k,v)){puts("Invalid value, missing section or profile too large.");continue;}lp_copy(doc,nextdoc);puts("Updated (not saved). ");}}
