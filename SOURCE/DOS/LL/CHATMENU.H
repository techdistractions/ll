/* QBasic-style menu bar with mnemonic and cursor navigation. No polling or
 * drawing on ordinary text entry: menus only invalidate on interaction. */
typedef struct {const char*label;unsigned char action,key;} MenuItem;
static const MenuItem file_items[]={{" Exit",10,'E'}};
static const MenuItem server_items[]={{" Connect          F2",2,'C'},{" Disconnect       F8",8,'D'},{" Options          F9",9,'O'}};
static const MenuItem channel_items[]={{" Join             F3",3,'J'},{" Channel list  Alt+L",12,'L'},{" Private message  F4",4,'M'},{" Part / close     F7",7,'P'}};
static const MenuItem view_items[]={{" Screen mode",11,'S'},{" Theme / profile",13,'T'},{" IRC text colours F6",6,'C'}};
static const MenuItem window_items[]={{" Previous chat",14,'P'},{" Next chat        F5",15,'N'}};
static const MenuItem help_items[]={{" Help             F1",1,'H'}};
static const MenuItem* const menu_items[]={file_items,server_items,channel_items,view_items,window_items,help_items};
static const unsigned char menu_sizes[]={1,3,4,3,2,1};
static const unsigned char menu_x[]={1,9,20,32,41,53};
static const unsigned char menu_scans[]={0x21,0x1f,0x2e,0x2f,0x11,0x23};
static const char* const menu_labels[]={"File","Server","Channel","View","Window","Help"};
static unsigned menu_row;
static unsigned menu_at(unsigned x){unsigned i;for(i=1;i<6;i++)if(x<menu_x[i])return i-1;return 5;}
static void menu_open(unsigned i){menu=20+i;menu_row=0;dirty=1;}
static unsigned menu_left(unsigned i){unsigned x=menu_x[i]-1;return x+25>screen_cols?screen_cols-25:x;}
static int menu_key(unsigned k){unsigned c=k&255,sc=k>>8,i=menu-20,j;if(c==27||(!c&&sc==0x44)){menu=0;dirty=1;return 1;}if(!c){for(j=0;j<6;j++)if(sc==menu_scans[j]){menu_open(j);return 1;}if(sc==0x4b){menu_open(i?i-1:5);return 1;}if(sc==0x4d){menu_open((i+1)%6);return 1;}if(sc==0x48){menu_row=menu_row?menu_row-1:menu_sizes[i]-1;dirty=1;return 1;}if(sc==0x50){menu_row=(menu_row+1)%menu_sizes[i];dirty=1;return 1;}return 1;}if(c==13){action(menu_items[i][menu_row].action);return 1;}for(j=0;j<menu_sizes[i];j++)if(upper((char)c)==menu_items[i][j].key){action(menu_items[i][j].action);return 1;}return 1;}
static void menu_click(unsigned x,unsigned y){unsigned i=menu-20,left=menu_left(i);if(!y){menu_open(menu_at(x));return;}if(x>=left&&x<left+25&&y>=2&&y<2+menu_sizes[i])action(menu_items[i][y-2].action);else{menu=0;dirty=1;}}
static void draw_menubar(void){unsigned i;field(0,0,screen_cols,"",CHAT_BAR);for(i=0;i<6;i++){unsigned a=menu==20+i?CHAT_MENU_SEL:CHAT_BAR;field(menu_x[i],0,len(menu_labels[i]),menu_labels[i],a);if(menu!=20+i)cell(menu_x[i],0,menu_labels[i][0],CHAT_ACCEL);}}
static void draw_menu(void){unsigned i=menu-20,j,x=menu_left(i),k,bottom=2+menu_sizes[i];const char*s;field(x,1,25,"",CHAT_MENU);field(x,bottom,25,"",CHAT_MENU);for(k=1;k<24;k++){cell(x+k,1,196,CHAT_MENU);cell(x+k,bottom,196,CHAT_MENU);}cell(x,1,218,CHAT_MENU);cell(x+24,1,191,CHAT_MENU);cell(x,bottom,192,CHAT_MENU);cell(x+24,bottom,217,CHAT_MENU);for(j=0;j<menu_sizes[i];j++){s=menu_items[i][j].label;field(x+1,j+2,23,s,j==menu_row?CHAT_MENU_SEL:CHAT_MENU);cell(x,j+2,179,CHAT_MENU);cell(x+24,j+2,179,CHAT_MENU);if(j!=menu_row){for(k=0;s[k]&&k<23;k++)if(upper(s[k])==menu_items[i][j].key){cell(x+1+k,j+2,s[k],CHAT_ACCEL);break;}}}}
static const char* const theme_labels[]={" Auto (adapter)"," QBasic blue / grey"," Classic Lite Link"," Dark / black"," Monochrome"};
static void theme_apply(unsigned n){if(n<=4){cfg.theme=n;theme_row=n;dirty=1;}else if(n==5){edit=cfg;if(cfg_save()){menu=0;status("Theme saved.");}else errornote("Cannot save theme to LLCHAT.INI.");dirty=1;}}
static void theme_key(unsigned k){unsigned c=k&255,sc=k>>8;if(c==27){menu=0;dirty=1;}else if(c>='0'&&c<='4')theme_apply(c-'0');else if(c=='s'||c=='S')theme_apply(5);else if(c==13)theme_apply(theme_row);else if(!c&&sc==0x48){theme_row=theme_row?theme_row-1:5;dirty=1;}else if(!c&&sc==0x50){theme_row=(theme_row+1)%6;dirty=1;}}
static void theme_click(unsigned x,unsigned y){unsigned dx=(screen_cols-80)/2,dy=(screen_rows-25)/2;if(x>=22+dx&&x<58+dx&&y>=6+dy&&y<=11+dy)theme_apply(y-6-dy);else{menu=0;dirty=1;}}
static void draw_theme(void){unsigned i,dx=(screen_cols-80)/2,dy=(screen_rows-25)/2;field(22+dx,5+dy,36," Theme / profile",CHAT_BAR);for(i=0;i<5;i++){unsigned a=theme_row==i?CHAT_MENU_SEL:CHAT_MENU;field(22+dx,6+dy+i,36,theme_labels[i],a);cell(22+dx,6+dy+i,'0'+i,a);if(cfg.theme==i)cell(55+dx,6+dy+i,'*',a);}field(22+dx,11+dy,36," S Save   Esc Close",theme_row==5?CHAT_MENU_SEL:CHAT_BAR);}
