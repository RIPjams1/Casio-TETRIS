#include <string.h>
#ifndef HOST
#include <fxcg/display.h>
#include <fxcg/keyboard.h>
#include <fxcg/system.h>
#include <fxcg/file.h>
#include <fxcg/rtc.h>
#endif
#include "font.h"

enum { THEMES=16, N=7, TOTAL=14, OLD_SIZE=208, PREVIOUS=256 };
typedef unsigned char Byte;
typedef unsigned short Pixel;
typedef struct {
    Byte theme, palette, font, style, board, pieces;
    Byte delay, animation, preview, active, spin, repeat;
} Settings;
typedef struct {
    unsigned magic, serial, seed, score, rows, fall;
    int x,y,turn,kind,next,over;
    Byte grid[20][10], version, speed, options, lock_resets;
    Settings prefs;
    unsigned check;
} Game;
static Game g;
static const Byte widths[]={10,8,6,10}, heights[]={20,16,12,16}, cells[]={10,12,16,11};
#define W (widths[g.prefs.active])
#define H (heights[g.prefs.active])
#define CELL (cells[g.prefs.active])
#define X0 (184-W*CELL/2)
#define Y0 (108-H*CELL/2)
// Keep presentation separate so saving always captures the settled board.
static Byte before[20][10];
static unsigned cleared, elapsed;
enum { FLASH_END=16, WIPE_END=41, CLEAR_END=57 };
static void advance_clear(unsigned ticks){
    elapsed+=ticks;
    if(elapsed>=CLEAR_END) cleared=0;
}
static Pixel *screen;
static const Pixel palettes[][9]={
    {0x10e5,0x4f99,0xfc6b,0x94bf,0xff09,0x3dff,0xf396,0x9751,0xe4ff},
    {0x0823,0x07ff,0xf81f,0x87e0,0xffe0,0x7bff,0xf963,0x07ec,0xfbff},
    {0x1885,0xfb0c,0xfe49,0xfad6,0xffb1,0xf18c,0xfc78,0xb3bf,0xfdb6},
    {0x0845,0x56fa,0x3dff,0x67ef,0x9fff,0x739f,0x073f,0x86d9,0x571e},
    {0x0801,0xef7d,0xef7d,0xef7d,0xef7d,0xef7d,0xef7d,0xef7d,0xef7d}
};
#define colour (palettes[g.prefs.palette])
// Classic, smaller pieces and five-cell pieces. Four bits per row.
static const unsigned shapes[TOTAL]={
    0x036,0x0f0,0x071,0x066,0x072,0x063,0x170,
    0x060,0x070,0x062,0x272,0x075,0x073,0x171
};
static const Byte first[]={0,7,0,10,0}, counts[]={7,3,10,4,14};
static int ink(int kind){return 1+kind%7;}
static unsigned shape(int kind,int turn){
    unsigned mask=shapes[kind];
    if(kind==3) return mask;
    int pivot=kind==1?3:2;
    while(turn--){
        unsigned rotated=0;
        for(int i=0;i<16;i++) if(mask&(1u<<i))
            rotated |= 1u<<(4*(i%4)+pivot-i/4);
        mask=rotated;
    }
    return mask;
}
static int fits(const Game *s,int x,int y,int turn){
    unsigned mask=shape(s->kind,turn);
    for(int i=0;i<16;i++) if(mask&(1u<<i)){
        int a=x+i%4,b=y+i/4;
        if((unsigned)a>=widths[s->prefs.active] || (unsigned)b>=heights[s->prefs.active] || s->grid[b][a]) return 0;
    }
    return 1;
}
static int draw_piece(void){
    g.seed=g.seed*1664525u+1013904223u;
    int set=g.prefs.pieces;
    return first[set]+(g.seed>>16)%counts[set];
}
static void spawn(void){
    g.kind=g.next;
    g.next=draw_piece();
    g.x=(W-4)/2;
    g.y=(shapes[g.kind]&7)?0:-1;
    g.turn=g.fall=g.lock_resets=0;
    g.over=!fits(&g,g.x,g.y,0);
}
static void start(unsigned seed){
    cleared=0;
    unsigned serial=g.serial;
    Settings prefs=g.prefs;
    Byte speed=g.speed,options=g.options;
    memset(&g,0,sizeof g);
    g.prefs=prefs;
    g.prefs.active=prefs.board;
    g.speed=speed;
    g.options=options;
    g.serial=serial;
    g.magic=0x44524601;
    g.version=1;
    g.seed=seed;
    g.next=draw_piece();
    spawn();
}
static int level(void){return g.rows>=60?11:1+g.rows/6;}
static void lock(void){
    unsigned mask=shape(g.kind,g.turn);
    for(int i=0;i<16;i++) if(mask&(1u<<i))
        g.grid[g.y+i/4][g.x+i%4]=ink(g.kind);
    memcpy(before,g.grid,sizeof before);
    cleared=elapsed=0;
    int dst=H;
    for(int r=H-1;r>=0;r--){
        int x=0;
        while(x<W && g.grid[r][x]) x++;
        if(x<W){
            --dst;
            if(dst!=r) memcpy(g.grid[dst],g.grid[r],W);
        }else cleared|=1u<<r;
    }
    memset(g.grid,0,dst*sizeof g.grid[0]);
    if(g.prefs.animation==1) cleared=0;
    g.score+=5+100*dst*dst*level();
    g.rows+=dst;
    spawn();
}
static int landing(void){
    int y=g.y;
    while(fits(&g,g.x,y+1,g.turn)) y++;
    return y;
}
static void rotate(void){
    int t=(g.turn+(g.prefs.spin?3:1))%4;
    if(g.kind==3) return;
    const int dx[]={0,-1,1,0,0,-2,2,0,0},dy[]={0,0,0,-1,1,0,0,-2,2};
    for(int i=0;i<(g.kind==1?9:5);i++) if(fits(&g,g.x+dx[i],g.y+dy[i],t)){
        g.x+=dx[i]; g.y+=dy[i]; g.turn=t;
        return;
    }
}

static unsigned hash_bytes(const Byte *p,unsigned count){
    unsigned h=2166136261u;
    for(unsigned i=0;i<count;i++) h=(h^p[i])*16777619u;
    return h;
}
static unsigned checksum(const Game *s){
    return hash_bytes((const Byte *)s,sizeof(Game)-4);
}
static int valid(const Game *s){
    const Settings *p=&s->prefs;
    if(p->board>=4 || p->active>=4 || p->pieces>=5 || p->palette>=5 ||
       p->theme>=THEMES || p->font>=3 || p->style>=4 || p->delay>=3 ||
       p->animation>=2 || p->preview>=2 || p->spin>=2 || p->repeat>=3) return 0;
    if(s->magic!=0x44524601 || s->check!=checksum(s) ||
       (unsigned)s->kind>=TOTAL || (unsigned)s->next>=TOTAL ||
       (unsigned)s->turn>3 || (unsigned)s->over>1 ||
       s->x < -2 || s->x>=10 || s->y < -2 || s->y>=20) return 0;
    for(int y=0;y<20;y++) for(int x=0;x<10;x++) if(s->grid[y][x]>8) return 0;
    return s->over || fits(s,s->x,s->y,s->turn);
}
// Alternate files so an interrupted write leaves the previous save intact.
static const Pixel path[2][18]={
    {'\\','\\','f','l','s','0','\\','D','R','I','F','T','0','.','S','A','V',0},
    {'\\','\\','f','l','s','0','\\','D','R','I','F','T','1','.','S','A','V',0}
};
static int readslot(int n,Game *s){
    int f=Bfile_OpenFile_OS(path[n],READ,0);
    if(f<0) return 0;
    int bytes=Bfile_GetFileSize_OS(f);
    if(bytes==PREVIOUS){
        Byte old[PREVIOUS];
        int len=Bfile_ReadFile_OS(f,old,PREVIOUS,0);
        Bfile_CloseFile_OS(f);
        if(len!=PREVIOUS) return 0;
        unsigned expected;
        memcpy(&expected,old+252,4);
        if(hash_bytes(old,252)!=expected) return 0;
        memset(s,0,sizeof *s);
        memcpy(s,old,252);
        s->check=checksum(s);
    }else if(bytes==OLD_SIZE){
        // Old layout: 48-byte header, 17 rows of 9, 3 settings bytes, checksum.
        Byte old[OLD_SIZE];
        int len=Bfile_ReadFile_OS(f,old,OLD_SIZE,0);
        Bfile_CloseFile_OS(f);
        if(len!=OLD_SIZE) return 0;
        unsigned expected;
        memcpy(&expected,old+204,4);
        if(hash_bytes(old,204)!=expected) return 0;
        memset(s,0,sizeof *s);
        memcpy(s,old,48);
        if(s->y < -2 || s->y>=17) return 0;
        s->y+=3;
        for(int r=0;r<17;r++) memcpy(s->grid[r+3],old+48+9*r,9);
        s->version=old[201];
        s->speed=old[202];
        s->options=old[203];
        s->check=checksum(s);
    }else{
        int len=bytes==sizeof *s ? Bfile_ReadFile_OS(f,s,sizeof *s,0) : 0;
        Bfile_CloseFile_OS(f);
        if(len!=sizeof *s) return 0;
    }
    if(s->magic!=0x44524601 || s->check!=checksum(s)) return 0;
    if(s->prefs.active>=4) return 0;
    if(s->version==0){
        // Keep the old board, score and compatible pieces. Convert retired shapes.
        if((unsigned)s->kind>7 || (unsigned)s->next>7 || (unsigned)s->turn>3 ||
           s->x < -2 || s->x>=10 || s->y < -2 || s->y>=20) return 0;
        if(s->kind==7) s->kind=4;
        if(s->next==7) s->next=4;
        if(!s->over && !fits(s,s->x,s->y,s->turn)){
            s->turn=0;
            s->x=3;
            s->y=(shapes[s->kind]&7)?0:-1;
            s->fall=0;
            s->over=!fits(s,s->x,s->y,0);
        }
        s->version=1;
        s->check=checksum(s);
    }
    return s->version==1 && s->speed<3 && s->options<4 && valid(s);
}
static int load(void){
    Game b;
    int ok=readslot(0,&g);
    if(readslot(1,&b) && (!ok || b.serial>g.serial)){g=b;return 1;}
    if(!ok) memset(&g,0,sizeof g);
    return ok;
}
static int save(void){
    Game temp;
    unsigned id=g.serial+1;
    int n=id&1;
    int f=Bfile_OpenFile_OS(path[n],READ,0);
    if(f>=0){
        // Only replace a Drift save or an incomplete file of our size.
        unsigned magic=0;
        int size=Bfile_GetFileSize_OS(f);
        int got=Bfile_ReadFile_OS(f,&magic,4,0);
        Bfile_CloseFile_OS(f);
        if((size!=sizeof g && size!=OLD_SIZE && size!=PREVIOUS) || got!=4 || (magic!=g.magic && magic!=0 && magic!=~0u)) return 0;
        if(Bfile_DeleteEntry(path[n])<0) return 0;
    }
    size_t size=sizeof g;
    if(Bfile_CreateEntry_OS(path[n],CREATEMODE_FILE,&size)<0) return 0;
    f=Bfile_OpenFile_OS(path[n],WRITE,0);
    if(f<0) return 0;
    temp=g;
    temp.serial=id;
    temp.check=checksum(&temp);
    int result=Bfile_WriteFile_OS(f,&temp,sizeof temp);
    Bfile_CloseFile_OS(f);
    if(result<0 || !readslot(n,&temp) || temp.serial!=id) return 0;
    g.serial=id;
    return 1;
}

enum { WHITE=0xf7df, GOLD=0xff09 };
typedef struct {const char *name; Pixel bg,panel,accent,text,muted,focus;} Theme;
static const Theme themes[THEMES]={
    {"Night",0x0885,0x1128,0x4f99,WHITE,0xadb9,GOLD},
    {"Berry",0x1805,0x308a,0xfcbf,WHITE,0xadb9,GOLD},
    {"Forest",0x0020,0x0924,0x97cd,WHITE,0xadb9,GOLD},
    {"Black",0,0x18e3,0xffae,WHITE,0xadb9,GOLD},
    {"Lava",0x2001,0x50c3,0xfd28,WHITE,0xff16,0xffce},
    {"Glacier",0x00c7,0x01ed,0x77ff,WHITE,0xae7e,0xffcd},
    {"Violet",0x1809,0x318f,0xcf1f,WHITE,0xcd9f,0x67fa},
    {"Citrus",0x10c0,0x21c1,0xe7e4,WHITE,0xd72f,0x67fe},
    {"Rose",0x3007,0x58ca,0xfdb7,WHITE,0xfdfb,0xffb1},
    {"Lagoon",0x0105,0x0208,0x57f6,WHITE,0x9f3b,0xfed0},
    {"Copper",0x18a2,0x39a5,0xfdad,WHITE,0xf635,0x87de},
    {"Arcade",0x0806,0x280e,0x17ff,WHITE,0xeddf,0xff09},
    {"Paper",0xffff,0xdefb,0x018e,0x08a3,0x326b,0x8803},
    {"Lemon",0xffda,0xff30,0x3240,0x18c0,0x5262,0x8802},
    {"Sky",0xd75f,0xa65e,0x114f,0x0885,0x224b,0x600a},
    {"Sakura",0xff3c,0xfdfa,0x780b,0x3007,0x62ab,0x280b}
};
#define THEME (themes[g.prefs.theme])
#define BG THEME.bg
#define PANEL THEME.panel
#define ACCENT THEME.accent
#define DIM THEME.muted
#define TEXT THEME.text
#define FOCUS THEME.focus
enum { PLAY, READY, PAUSED, LOST, ERROR_SAVE, SAVING, SAVED, UNSAVED, SETTINGS, CONFIRM };
enum { HIDE_GHOST=1, EXTRA_BRIGHT=2 };
enum { ROWS=7, ITEMS=14 };
static int selection;
static const Byte limits[ITEMS]={3,2,2,3,2,2,3,THEMES,5,3,4,4,5,2};
static Byte *setting(int i){
    Settings *p=&g.prefs;
    Byte *fields[]={&g.speed,0,0,&p->delay,&p->animation,&p->preview,&p->repeat,
                    &p->theme,&p->palette,&p->font,&p->style,&p->board,&p->pieces,&p->spin};
    return fields[i];
}
static int value(int i){
    if(i==1) return !!(g.options&EXTRA_BRIGHT);
    if(i==2) return !!(g.options&HIDE_GHOST);
    return *setting(i);
}
static void adjust(int edge){
    if(edge&256) selection=(selection+ITEMS-1)%ITEMS;
    if(edge&8) selection=(selection+1)%ITEMS;
    if(edge&512) selection=(selection+ROWS)%ITEMS;
    if(edge&3){
        int i=selection;
        if(i==1) g.options^=EXTRA_BRIGHT;
        else if(i==2) g.options^=HIDE_GHOST;
        else{
            int n=limits[i];
            *setting(i)=(value(i)+((edge&1)?n-1:1))%n;
            if(i==12) g.next=draw_piece();
        }
    }
}
static unsigned gravity(void){
    unsigned ticks=92-7*level();
    if(g.speed==1) return ticks*2/3;
    if(g.speed==2) return ticks*3/2;
    return ticks;
}
// RTC ticks at 128 Hz. Reuse the saved fall clock while resting.
enum { LOCK_TICKS=72, MAX_RESETS=8 };
static int grounded(void){
    return !fits(&g,g.x,g.y+1,g.turn);
}
static int advance_piece(unsigned dt,int down,int drop,int moved,int was_grounded){
    if(drop){
        g.y=landing();
        lock();
        return 1;
    }
    int resting=grounded();
    if(resting!=was_grounded){
        g.fall=0;
    }else if(resting && moved && g.lock_resets<MAX_RESETS){
        g.lock_resets++;
        g.fall=0;
    }
    unsigned delay=gravity();
    // Keep longer slow-level windows. Holding DOWN never shortens the grace period.
    if(resting){
        if(g.prefs.delay==1) delay=32;
        else if(g.prefs.delay==2) delay=128;
        else if(delay<LOCK_TICKS) delay=LOCK_TICKS;
    }else if(down) delay=5;
    g.fall+=dt;
    if(g.fall<delay) return 0;
    g.fall=0;
    if(resting) lock();
    else g.y++;
    return 1;
}
static void rect(int x,int y,int w,int h,Pixel c){
    for(int j=0;j<h;j++){
        Pixel *p=screen+(y+j)*384+x;
        for(int i=0;i<w;i++) p[i]=c;
    }
}
static void label(int x,int y,const char *str,Pixel c,int scale){
    while(*str){
        const Byte *letter=glyph[g.prefs.font][*str++-32];
        for(int j=0;j<14;j++) for(int i=0;i<8;i++)
            if(letter[j]&(1<<i)) rect(x+i*scale,y+j*scale,scale,scale,c);
        x+=8*scale;
    }
}
static void number(int y,unsigned n,int len){
    char buf[7];
    buf[len]=0;
    do{buf[--len]='0'+n%10;n/=10;}while(len);
    label(16,y,buf,WHITE,2);
}
static void block(int x,int y,int k,int d){
    int n=d-1;
    Pixel c=colour[k];
    rect(x,y,n,n,c);
    if(!k) return;
    Pixel shadow=(c>>1)&0x7bef;
    switch(g.prefs.style){
        case 0: rect(x+1,y+1,n-2,1,WHITE);rect(x,y+n-2,n,2,shadow);break;
        case 2: rect(x+2,y+2,n-4,n-4,colour[0]);break;
        case 3: rect(x+1,y+1,n-2,n-2,shadow);rect(x+2,y+2,n-4,n-4,c);break;
    }
}
static void tile(int x,int y,int k){block(x,y,k,CELL);}
static void settings_screen(void){
    static const char *names[ITEMS]={
        "Speed","Grid contrast","Landing guide","Lock time","Row animation","Next preview","Move repeat",
        "Theme","Block colours","Font","Block style","Board size","Piece set","Rotation"
    };
    static const char *choices[ITEMS][5]={
        {"Normal","Fast","Slow"},{"Normal","High"},{"On","Off"},
        {"Normal","Short","Long"},{"On","Off"},{"On","Off"},{"Normal","Fast","Slow"},
        {0},{"Classic","Neon","Sunset","Ocean","Mono"},
        {"Bold","Regular","Italic"},{"Bevel","Flat","Outline","Inset"},
        {"10 x 20","8 x 16","6 x 12","10 x 16"},{"Classic","Mini","Mixed","Five","All"},
        {"Right","Left"}
    };
    int firstrow=selection/ROWS*ROWS;
    label(10,5,firstrow?"STYLE + BOARD   2/2":"GAMEPLAY        1/2",ACCENT,1);
    label(259,5,"F2 Switch page",TEXT,1);
    rect(8,23,368,1,ACCENT);
    for(int r=0;r<ROWS;r++){
        int i=firstrow+r,y=31+20*r;
        if(selection==i) rect(8,y-2,232,18,PANEL);
        label(14,y,names[i],selection==i?FOCUS:TEXT,1);
        if(selection==i){label(127,y,"<",FOCUS,1);label(226,y,">",FOCUS,1);}
        label(146,y,i==7?THEME.name:choices[i][value(i)],ACCENT,1);
    }
    int b=g.prefs.board,w=widths[b],h=heights[b],d=140/h;
    int x0=309-w*d/2,y0=96-h*d/2;
    rect(x0-1,y0-1,w*d+1,h*d+1,(g.options&EXTRA_BRIGHT)?0xce9b:0x74b7);
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        int k=(y>=h-1-(x*3%4) && x!=w/2)?1+(x+2*y)%7:0;
        block(x0+x*d,y0+y*d,k,d);
    }
    int kind=g.next;
    for(int i=0;i<16;i++) if(shapes[kind]&(1u<<i))
        block(x0+(w/2-2+i%4)*d,y0+(2+i/4)*d,ink(kind),d);
    label(10,172,g.prefs.board!=g.prefs.active?"Size changes next game. F3 New game":"UP/DOWN Select   <> Change   F3 New game",DIM,1);
    label(10,193,"F1 Back      MENU Save + quit",ACCENT,1);
}
static void draw_clear(void){
    int gaps=0;
    for(int r=H-1;r>=0;r--){
        int y=Y0+CELL*r;
        if(cleared&(1u<<r)){
            gaps++;
            if(elapsed>=WIPE_END) continue;
            for(int x=0;x<W;x++){
                int left=X0+CELL*x;
                int distance=x<W/2?W/2-1-x:x-W/2;
                int age=(int)elapsed-FLASH_END-(25*distance)/(W/2);
                if(elapsed<FLASH_END){
                    rect(left,y,CELL-1,CELL-1,elapsed<10?WHITE:GOLD);
                }else if(age<0){
                    tile(left,y,before[r][x]);
                    rect(left,y+CELL/2-2,CELL-1,3,GOLD);
                }else if(age<5){
                    rect(left,y+age,CELL-1,CELL-1-2*age,WHITE);
                }
            }
        }else{
            if(elapsed>=WIPE_END){
                int t=elapsed-WIPE_END;
                y+=CELL*gaps*t*t/256;
            }
            for(int x=0;x<W;x++) if(before[r][x])
                tile(X0+CELL*x,y,before[r][x]);
        }
    }
}
static void render(int mode){
    rect(0,0,384,216,BG);
    if(mode==SETTINGS){settings_screen();return;}
    if(mode==CONFIRM){
        rect(29,45,326,126,PANEL);
        label(97,59,"NEW GAME?",FOCUS,2);
        label(52,99,"This replaces the current game.",TEXT,1);
        label(52,132,"SHIFT Start over    F1 Cancel",ACCENT,1);
        return;
    }
    rect(X0-3,Y0-3,W*CELL+5,H*CELL+5,ACCENT);
    rect(X0-2,Y0-2,W*CELL+3,H*CELL+3,(g.options&EXTRA_BRIGHT)?0xce9b:0x74b7);
    for(int y=0;y<H;y++) for(int x=0;x<W;x++)
        tile(X0+CELL*x,Y0+CELL*y,cleared?0:g.grid[y][x]);
    if(cleared) draw_clear();
    else if(!g.over){
        int ghost=(g.options&HIDE_GHOST)?g.y:landing();
        unsigned mask=shape(g.kind,g.turn);
        for(int i=0;i<16;i++) if(mask&(1<<i)){
            int x=X0+CELL*(g.x+i%4);
            int y=Y0+CELL*(ghost+i/4);
            rect(x,y,CELL-1,CELL-1,colour[ink(g.kind)]);
            rect(x+1,y+1,CELL-3,CELL-3,colour[0]);
        }
        for(int i=0;i<16;i++) if(mask&(1<<i))
            tile(X0+CELL*(g.x+i%4),Y0+CELL*(g.y+i/4),ink(g.kind));
    }
    label(15,0,"CASIO",DIM,1);
    label(15,11,"TETRIS",ACCENT,2);
    rect(16,37,95,2,ACCENT);
    label(16,51,"SCORE",DIM,1); number(65,g.score,6);
    label(16,102,"LINES",DIM,1); number(116,g.rows,4);
    label(16,153,"LEVEL",DIM,1); number(167,level(),2);
    if(g.prefs.preview){
        label(255,27,"F1  Settings",ACCENT,1);
    }else{
        rect(252,8,122,55,PANEL);
        label(262,27,"NEXT",ACCENT,1);
        for(int i=0;i<16;i++) if(shapes[g.next]&(1<<i))
            block(320+10*(i%4),25+10*(i/4),ink(g.next),10);
    }
    label(255,76,"<>    Move",TEXT,1);
    label(255,96,"SHIFT Rotate",TEXT,1);
    label(255,116,"DOWN  Faster",TEXT,1);
    label(255,136,"UP    Drop",TEXT,1);
    label(255,156,"F1    Settings",TEXT,1);
    label(255,188,"MENU  Save+quit",ACCENT,1);
    if(mode!=PLAY){
        static const char *title[]={"","CASIO TETRIS","PAUSED","GAME OVER","SAVE FAILED","SAVING","SAVED","UNSAVED"};
        static const char *hint[]={"","SHIFT Start","SHIFT Resume","SHIFT New game","MENU Retry  F6 Leave","","MENU  Apps   F1   Back","MENU  Apps   F1   Back"};
        rect(85,73,206,70,FOCUS);
        rect(87,75,202,66,PANEL);
        label(188-8*strlen(title[mode]),82,title[mode],FOCUS,2);
        label(188-4*strlen(hint[mode]),116,hint[mode],TEXT,1);
    }
}
#ifndef HOST
static int held(int key){
    volatile const Pixel *matrix=(volatile const Pixel *)0xa44b0000;
    int row=key%10;
    return (matrix[row/2]>>(key/10-1+8*(row%2)))&1;
}
static int keys(void){
    return held(KEY_PRGM_LEFT) | held(KEY_PRGM_RIGHT)*2 |
           held(KEY_PRGM_SHIFT)*4 | held(KEY_PRGM_DOWN)*8 |
           held(KEY_PRGM_F1)*32 |
           (held(KEY_PRGM_MENU)||held(KEY_PRGM_EXIT))*64 | held(KEY_PRGM_F6)*128 |
           held(KEY_PRGM_UP)*256 | held(KEY_PRGM_F2)*512 | held(KEY_PRGM_F3)*1024;
}
int main(void){
    screen=GetVRAMAddress();
    int mode=READY,back=READY;
    if(load()) mode=g.over?LOST:PAUSED;
    else start(RTC_GetTicks());
    unsigned last=RTC_GetTicks(),repeat=0;
    int previous=2047,dirty=1;
    for(;;){
        if(dirty){
            render(mode);
            Bdisp_PutDisp_DD();
            dirty=0;
        }
        unsigned now=RTC_GetTicks(),dt=now-last;
        if(dt<2){OS_InnerWait_ms(5);continue;}
        last=now;
        if(dt>12) dt=2;
        int k=keys(),edge=k&~previous;
        previous=k;
        if((edge&64) || (mode==ERROR_SAVE && (edge&128))){
            cleared=0;
            if(!(mode==ERROR_SAVE && (edge&128))){
                render(SAVING);
                Bdisp_PutDisp_DD();
                if(!save()){mode=ERROR_SAVE;dirty=1;continue;}
            }
            render(mode==ERROR_SAVE ? UNSAVED : SAVED);
            Bdisp_PutDisp_DD();
            // GetKey lets the OS switch to another app or power down.
            // Ignore queued key presses from gameplay.
            int key;
            do { GetKey(&key); } while(key!=KEY_CTRL_F1 || !held(KEY_PRGM_F1));
            last=RTC_GetTicks();
            mode=g.over?LOST:PAUSED;
            previous=2047;
            dirty=1;
            continue;
        }
        if(mode==CONFIRM){
            if(edge&32){mode=SETTINGS;dirty=1;}
            else if(edge&4){start(now);mode=PLAY;dirty=1;}
            continue;
        }
        if((edge&32) && mode!=ERROR_SAVE){
            if(mode==SETTINGS) mode=back;
            else {back=mode;mode=SETTINGS;selection=0;}
            dirty=1;
            continue;
        }
        if(mode==SETTINGS){
            if(edge&1024){mode=CONFIRM;dirty=1;}
            else if(edge){adjust(edge);dirty=1;}
            continue;
        }
        if(mode!=PLAY){
            if(edge&4){
                if(g.over) start(now);
                mode=PLAY;
                dirty=1;
            }
            continue;
        }
        if(cleared){
            advance_clear(dt);
            if(!cleared && g.over) mode=LOST;
            dirty=1;
            continue;
        }
        int resting=grounded(),old_x=g.x,old_turn=g.turn;
        int dx=(k&2)/2-(k&1);
        if(dx && ((edge&3) || repeat<=dt)){
            repeat=(edge&3)?22:(g.prefs.repeat==1?5:g.prefs.repeat==2?13:8);
            if(fits(&g,g.x+dx,g.y,g.turn)){g.x+=dx;dirty=1;}
        }else repeat=repeat>dt?repeat-dt:0;
        if(edge&4){rotate();dirty=1;}
        int moved=g.x!=old_x || g.turn!=old_turn;
        if(advance_piece(dt,k&8,edge&256,moved,resting)) dirty=1;
        if(g.over && !cleared) mode=LOST;
    }
}
#endif
