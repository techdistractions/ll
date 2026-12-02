/* Only b11 impacted paths; no network or mail regression. */
int main(void){
#ifdef LW_GUI
unsigned i,j,p,y,fg,bg,style;unsigned char b,want;LWRow r;LWSpan v;static unsigned char old[65536];
video=vmem;font=fmem;for(i=0;i<sizeof fmem;i++)fmem[i]=(unsigned char)(i*13U+i/8U);adapter=VGA;screenrows=60;spacing=2;applyprefs();
/* Batched UI vs original glyph output, including clipping and style. */
for(style=0;style<8;style++){static unsigned char ref[4][65536];memset(model,0,sizeof model);calls=0;for(i=0;i<4;i++)glyph(76+i,0,"ABCD"[i],style);memcpy(ref,model,sizeof model);assert(calls==32);memset(model,0,sizeof model);calls=0;text(76,0,"ABCDEFG",style);assert(calls==8&&!memcmp(ref,model,sizeof model));}
puts("PASS batched UI text equals glyph reference, 32 -> 8 span calls for four characters");
ws_init(&page,WS_RAM);ws_init(&spans,WS_RAM);memset(&r,0,sizeof r);strcpy(r.text,"Plain text");assert(emit(0,&r));calls=0;drawrow(24,0);assert(calls==pitch);puts("PASS plain row uses one span per scanline (10 total at normal spacing)");
memset(&r,0,sizeof r);strcpy(r.text,"AaBbCcDd");r.count=4;r.spans[0].start=0;r.spans[1].start=2;r.spans[1].style=LW_LINK;r.spans[1].link=1;r.spans[2].start=4;r.spans[2].style=LW_BOLD|LW_ITALIC;r.spans[3].start=6;r.spans[3].style=LW_HEADING;assert(emit(0,&r));focus=1;focuscol=2;
for(theme=0;theme<2;theme++){memset(model,0,sizeof model);drawrow(24,1);for(y=0;y<pitch;y++)for(j=0;j<79;j++){bg=theme?0:15;fg=theme?15:0;b=0;if(y<8&&j&&j<=strlen(r.text)){v=lw_at(&r,j-1);style=v.style;fg=style&LW_LINK?linkcolour:style&LW_HEADING?headcolour:fg;if(fg==bg)fg=bg?0:15;if(v.link==1){fg=15;bg=1;}b=font[(unsigned char)r.text[j-1]*8+y];if(style&LW_BOLD)b|=b>>1;if(style&LW_ITALIC&&y<4)b>>=1;if(style&LW_LINK&&y==7)b=255;}for(p=0;p<4;p++){want=(unsigned char)(((fg&(1<<p))?b:0)|((bg&(1<<p))?(unsigned char)~b:0));assert(model[p][voff(j,24+y)]==want);}}}
puts("PASS mixed inline styles, focus and both themes match four-plane reference");release();
/* Delta scrollbar equivalent to full paint, including unchanged thumb. */
for(i=CGA;i<=VGA;i++){adapter=i;screenrows=i==CGA?25:i==VGA?60:43;applyprefs();rows=3000;top=0;painted=0;memset(vmem,0x55,sizeof vmem);scrollbar();painted=1;memcpy(old,vmem,sizeof old);top=1;scrollbar();assert(!memcmp(old,vmem,sizeof old));top=1500;scrollbar();memcpy(old,vmem,sizeof old);painted=0;scrollbar();assert(!memcmp(old,vmem,sizeof old));}
puts("PASS unchanged thumb skips writes; changed thumb equals full repaint in four adapter address models");
#ifdef LW_VBE
#endif
#else
puts("PASS text frontend host compilation (no renderer change)");
#endif
return 0;}
