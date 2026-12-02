/* W13A: native text geometry. Supported surface: page 0, 80..132 columns,
 * 25..60 rows; physical VRAM and BIOS page length checked before writing.
 * Nonstandard geometry is retained when BIOS reports mode 2/3/7.
 * Standard EGA/VGA modes may be selected on known colour hardware only. */
static unsigned chat_bda(unsigned),chat_card(void);
static void chat_scan(unsigned),chat_font(unsigned),chat_page(unsigned);
#ifdef LLCHAT_HOST_TEST
static void chat_blit(void);
static void chat_blit_span(unsigned,unsigned);
#else
static void chat_copy_video(unsigned,unsigned,unsigned,unsigned,unsigned);
#pragma aux chat_bda="push es" "mov ax,40h" "mov es,ax" "mov ax,es:[bx]" "pop es" parm [bx] value [ax] modify [ax];
/* VGA display-combination query, then EGA information (BL remains 10h on CGA). */
#pragma aux chat_card="push bp" "mov ax,1a00h" "int 10h" "cmp al,1ah" "jne short CE" "mov ax,2" "jmp short CD" "CE:" "mov ah,12h" "mov bx,10h" "int 10h" "xor ax,ax" "cmp bl,3" "ja short CD" "inc ax" "CD:" "pop bp" value [ax] modify [ax bx cx dx];
#pragma aux chat_scan="push bp" "mov ah,12h" "mov bl,30h" "int 10h" "pop bp" parm [ax] modify [ax bx cx dx];
#pragma aux chat_font="push bp" "xor bx,bx" "int 10h" "pop bp" parm [ax] modify [ax bx cx dx];
#pragma aux chat_page="mov ah,5" "int 10h" parm [ax] modify [ax];
#pragma aux chat_copy_video="push ds" "push es" "mov es,ax" "mov ds,dx" "cld" "rep movsw" "pop es" "pop ds" parm [ax] [dx] [si] [cx] [di] modify [di si cx];
static void chat_blit_span(unsigned off,unsigned n){u32 ptr=(u32)(video+off);chat_copy_video(screen_seg,(u16)(ptr>>16),(u16)ptr,n,off*2);}
static void chat_blit(void){chat_blit_span(0,screen_cols*screen_rows);}
#endif
static unsigned screen_card,initial_cols,initial_rows,initial_page,mode_changed,screen_preference_failed;
static int geometry(unsigned m,unsigned card,unsigned pagebytes,unsigned rowbyte,unsigned *c,unsigned *r){unsigned mode=m&127,cols=m>>8,rows=25;if(mode!=2&&mode!=3&&mode!=7)return 0;if(cols<80||cols>132)return 0;if(card&&rowbyte>=24&&rowbyte<=59)rows=rowbyte+1;else if(cols!=80)return 0;if((u32)cols*rows*2>pagebytes||(u32)cols*rows*2>(mode==7?4096UL:32768UL))return 0;*c=cols;*r=rows;return 1;}
static int read_geometry(unsigned *c,unsigned *r){return geometry(chat_mode(),screen_card,chat_bda(0x4c),chat_bda(0x84)&255,c,r);}
static int reserve_video(unsigned n){u16 CFAR*p;if(n<=video_capacity)return 1;p=(u16 CFAR*)chat_rawalloc(n*sizeof(u16));if(!p)return 0;if(video!=base_video)chat_free(video);video=p;video_capacity=n;return 1;}
static void release_video(void){if(video!=base_video)chat_free(video);video=base_video;video_capacity=2000;}
static int layout(unsigned c,unsigned r,unsigned width){if(c<80||c>132||r<25||r>60||width<12||width>40||!reserve_video(c*r))return 0;if(c*r<=2000)release_video();screen_cols=c;screen_rows=r;nick_width=width;reflow();return 1;}
static int standard_rows(unsigned r){return r==25||r==28||r==43||r==50;}
static int can_select(unsigned r){if(mono||initial_cols!=80||!standard_rows(initial_rows))return 0;if(r==25)return screen_card!=0;if(r==43)return screen_card!=0;if(r==28||r==50)return screen_card==2;return 0;}
static void program_rows(unsigned r){if(screen_card==2)chat_scan(r==43?1:2);chat_setmode(old_mode);if(r==28)chat_font(0x1111);else if(r==43||r==50)chat_font(0x1112);chat_page(0);}
static void fit_cursor(void){unsigned h=screen_card?chat_bda(0x85)&255:mono?14:8;if(h<4||h>32)h=mono?14:8;chat_cursor(((h-2)<<8)|(h-1));}
static void mouse_bind(void){mouse=0;old_buttons=0;if(chat_mouse_present()&&chat_mouse_init()){mouse=1;chat_mouse_range(7,screen_cols*8-1);chat_mouse_range(8,screen_rows*8-1);chat_mouse_show(1);}}
static int select_rows(unsigned r){unsigned c,actual,prev=screen_rows;int was_mouse=mouse;if(screen_cols==80&&screen_rows==r)return 1;if(!can_select(r)||!reserve_video(80*r))return 0;if(was_mouse){chat_mouse_show(2);mouse=0;}program_rows(r);if(!read_geometry(&c,&actual)||c!=80||actual!=r){program_rows(prev);fit_cursor();if(was_mouse)mouse_bind();return 0;}layout(c,actual,nick_width);mode_changed=1;fit_cursor();if(was_mouse)mouse_bind();return 1;}
static int screen_start(unsigned m){unsigned c,r;mode_changed=screen_preference_failed=0;screen_card=chat_card();if(!geometry(m,screen_card,chat_bda(0x4c),chat_bda(0x84)&255,&c,&r))return 0;initial_cols=c;initial_rows=r;initial_page=chat_bda(0x62)&255;mono=old_mode==7;screen_seg=mono?0xb000:0xb800;if(!layout(c,r,cfg.nickwidth))return 0;chat_page(0);if(cfg.screen&&cfg.screen!=r&&!select_rows(cfg.screen))screen_preference_failed=1;fit_cursor();mouse_bind();return 1;}
static void screen_end(void){if(mouse)chat_mouse_show(2);if(mode_changed)program_rows(initial_rows);chat_page(initial_page);release_video();}
static void view_apply(unsigned n){unsigned r=0;if(n==0){cfg.screen=0;menu=0;dirty=1;return;}if(n==1)r=25;else if(n==2)r=28;else if(n==3)r=43;else if(n==4)r=50;if(r){menu=0;if(select_rows(r))cfg.screen=r;else errornote("Screen mode unavailable on this adapter or insufficient RAM.");}else if(n==5||n==6){unsigned w=nick_width;if(n==5&&w>12)w-=w-12<4?w-12:4;if(n==6&&w<40)w+=40-w<4?40-w:4;layout(screen_cols,screen_rows,w);cfg.nickwidth=w;}else if(n==7){edit=cfg;menu=0;if(cfg_save())status("Screen preferences saved.");else errornote("Cannot save LLCHAT.INI.");}dirty=1;}
static unsigned view_row;
static void view_key(unsigned k){unsigned c=k&255,sc=k>>8;if(c==27){menu=0;dirty=1;}else if(c>='0'&&c<='4')view_apply(c-'0');else if(c=='-'||c=='n'||c=='N')view_apply(5);else if(c=='+'||c=='w'||c=='W')view_apply(6);else if(c=='s'||c=='S')view_apply(7);else if(c==13)view_apply(view_row);else if(!c&&sc==0x48){view_row=view_row?view_row-1:7;dirty=1;}else if(!c&&sc==0x50){view_row=(view_row+1)%8;dirty=1;}}
static void view_click(unsigned x,unsigned y){if(x>=45&&x<80&&y>=2&&y<=9)view_apply(y-2);else{menu=0;dirty=1;}}
static void draw_view(void){unsigned i;char b[30];static const char *items[]={" 0 Keep current mode (auto)"," 1 80 x 25"," 2 80 x 28 (VGA)"," 3 80 x 43 (EGA/VGA)"," 4 80 x 50 (VGA)"," - Narrower nickname pane"," + Wider nickname pane"," S Save screen preferences"};for(i=0;i<8;i++)field(45,2+i,35,items[i],i==view_row?CHAT_MENU_SEL:CHAT_MENU);cp(b," Nick pane: ");lld_decimal(b,nick_width);field(45,10,35,b,CHAT_BAR);}
