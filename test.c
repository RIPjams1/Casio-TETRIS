#define HOST
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum {READ, WRITE, CREATEMODE_FILE};
static unsigned char data[2][512];
static int size[2],fail;
static int slot(const unsigned short *p){return p[12]-'0';}
static int Bfile_OpenFile_OS(const unsigned short *p,int m,int z){
    (void)m;(void)z;
    return size[slot(p)]?slot(p):-1;
}
static int Bfile_GetFileSize_OS(int f){return size[f];}
static int Bfile_CloseFile_OS(int f){return f;}
static int Bfile_DeleteEntry(const unsigned short *p){size[slot(p)]=0;return 0;}
static int Bfile_CreateEntry_OS(const unsigned short *p,int m,size_t *n){
    (void)m;assert(*n<=512);size[slot(p)]=*n;return 0;
}
static int Bfile_ReadFile_OS(int f,void *p,int n,int offset){
    assert(offset==0 && n<=size[f]);memcpy(p,data[f],n);return n;
}
static int Bfile_WriteFile_OS(int f,const void *p,int n){
    memcpy(data[f],p,fail?16:n);return fail?-1:n;
}
#include "casio_tetris.c"
static Pixel framebuffer[384*216];
int main(void){
    screen=framebuffer;
    assert(!load());
    start(123);
    for(int k=0;k<N;k++){
        g.kind=k;g.x=3;g.y=4;
        for(int t=0;t<4;t++){
            assert(__builtin_popcount(shape(k,t))==4);
            rotate();
            assert(g.turn==(k==3?0:(t+1)%4));
        }
    }
    g.kind=1;g.x=3;g.y=H-2;
    memset(g.grid[H-1],1,W);
    memset(g.grid[H-1]+3,0,4);
    lock();
    assert(g.rows==1 && g.score==105);
    rotate();g.fall=33;
    assert(save());
    Game expected=g;
    g.y++;assert(save());
    data[0][74]^=1;
    assert(load() && g.serial==1);
    assert(!memcmp(&expected,&g,sizeof g-4));
    g.score++;
    fail=1;
    assert(!save());
    assert(load() && g.score==105);
    fail=0;
    assert(save());
    assert(load() && g.serial==2);
    for(int i=0;i<10000;i++){
        if(g.over) start(i);
        for(int j=0;j<i%4;j++) rotate();
        int dx=i%2?1:-1;
        for(int j=0;j<i%6;j++) if(fits(&g,g.x+dx,g.y,g.turn)) g.x+=dx;
        assert(fits(&g,g.x,g.y,g.turn));
        if(i==9){
            render(PLAY);
            FILE *f=fopen("build/screen.raw","wb");
            fwrite(screen,1,sizeof framebuffer,f);
            fclose(f);
        }
        if(i<100) for(int j=0;j<=UNSAVED;j++) render(j);
        g.y=landing();lock();
        assert(save());
        expected=g;
        memset(&g,0,sizeof g);
        assert(load() && !memcmp(&expected,&g,sizeof g-4));
    }
    start(42);
    g.version=0;g.kind=7;g.next=7;g.score=321;g.grid[16][0]=8;
    g.check=checksum(&g);
    memcpy(data[g.serial&1],&g,sizeof g);
    assert(load() && g.version==1 && g.kind==4 && g.next==4);
    assert(g.grid[16][0]==8 && g.score==321);
    assert(save() && load());
    unsigned normal=gravity();
    adjust(2);assert(gravity()<normal);
    adjust(2);assert(gravity()>normal);
    adjust(8);adjust(1);assert(g.options==EXTRA_BRIGHT);
    adjust(8);adjust(2);assert(g.options==3);
    render(SETTINGS);
    FILE *menu=fopen("build/menu.raw","wb");
    fwrite(screen,1,sizeof framebuffer,menu);
    fclose(menu);
    assert(save());
    memset(&g,0,sizeof g);
    assert(load() && g.speed==2 && g.options==3);
    start(99);
    assert(g.speed==2 && g.options==3);
    memset(&g,0,sizeof g);
    start(42);
    size[0]=size[1]=0;
    g.kind=1;g.turn=1;g.x=2;g.y=H-4;
    for(int r=H-2;r<H;r++) for(int x=0;x<W;x++)
        if(x!=4) g.grid[r][x]=1+(x/2+r)%7;
    for(int x=0;x<W;x++) if(x!=4 && x!=5){
        g.grid[H-3][x]=1+x%7;
        if(x<3 || x==8) g.grid[H-4][x]=5;
    }
    FILE *frames=fopen("build/clear.raw","wb");
    render(PLAY);fwrite(screen,1,sizeof framebuffer,frames);
    lock();
    assert(cleared==(3u<<(H-2)) && g.rows==2 && g.score==405);
    assert(save() && load() && g.grid[H-1][4]==2 && g.rows==2);
    while(cleared){
        render(PLAY);
        if(elapsed==0) assert(screen[(Y0+CELL*(H-1))*384+X0]==WHITE);
        if(elapsed==24) assert(screen[(Y0+CELL*(H-1))*384+X0+4*CELL]==colour[0]);
        fwrite(screen,1,sizeof framebuffer,frames);
        advance_clear(2);
    }
    render(PLAY);fwrite(screen,1,sizeof framebuffer,frames);
    fclose(frames);
    assert(g.rows==2 && g.score==405);
    // Load an original 9x17 save, then replace both alternating slots.
    size[0]=size[1]=OLD_SIZE;
    memset(data,0,sizeof data);
    start(18);
    g.serial=2;g.score=998;g.speed=2;g.y=2;
    memcpy(data[0],&g,48);
    data[0][48+16*9+8]=5;
    data[0][201]=1;data[0][202]=2;data[0][203]=3;
    unsigned h=hash_bytes(data[0],204);
    memcpy(data[0]+204,&h,4);
    memcpy(data[1],data[0],OLD_SIZE);
    assert(load() && g.y==5 && g.grid[19][8]==5 && g.grid[19][9]==0);
    assert(g.options==3 && g.speed==2 && g.score==998);
    assert(save() && save() && load() && g.grid[19][8]==5 && g.y==5);
    assert(size[0]==sizeof g && size[1]==sizeof g);
    start(42);
    g.rows=60;g.speed=1;g.kind=3;g.y=H-3;
    assert(!grounded());
    assert(advance_piece(5,1,0,0,0) && grounded());
    assert(!advance_piece(60,1,0,0,1));
    g.x++;
    assert(!advance_piece(2,1,0,1,1) && g.lock_resets==1);
    assert(save() && load() && g.fall==2 && g.lock_resets==1);
    assert(!advance_piece(69,1,0,0,1));
    assert(advance_piece(1,1,0,0,1) && g.score==5 && !g.lock_resets);
    start(1);
    g.kind=3;g.y=H-4;g.grid[H-2][4]=1;
    assert(grounded() && !advance_piece(50,1,0,0,1));
    g.x++;
    assert(!grounded() && !advance_piece(2,1,0,1,1) && g.fall==2);
    assert(advance_piece(2,0,1,0,0) && g.score==5);
    start(2);
    g.kind=1;g.y=H-2;g.speed=1;g.rows=60;
    assert(grounded());
    for(int i=0;i<MAX_RESETS;i++){
        g.x+=i%2?-1:1;
        assert(!advance_piece(5,0,0,1,1) && g.fall==5);
    }
    assert(advance_piece(67,0,0,1,1) && g.score==5);
    start(45);
    size[0]=size[1]=PREVIOUS;
    g.serial=2;g.score=313;
    memcpy(data[0],&g,252);
    h=hash_bytes(data[0],252);
    memcpy(data[0]+252,&h,4);
    memcpy(data[1],data[0],256);
    assert(load() && g.score==313 && W==10 && H==20);
    assert(save() && save());
    selection=0;
    for(int i=0;i<ITEMS;i++){
        int original=value(i);
        for(int j=0;j<limits[i];j++){
            adjust(2);render(SETTINGS);
            assert(value(i)==(original+j+1)%limits[i]);
        }
        adjust(8);
    }
    adjust(512);assert(selection==7);
    g.prefs.theme=1;g.prefs.palette=2;g.prefs.style=3;
    selection=8;
    render(SETTINGS);
    FILE *style=fopen("build/style.raw","wb");
    fwrite(screen,1,sizeof framebuffer,style);
    fclose(style);
    for(int b=0;b<4;b++) for(int set=0;set<5;set++){
        g.prefs.board=b;g.prefs.pieces=set;g.prefs.font=set%3;
        g.prefs.spin=set%2;g.prefs.style=b;
        start(314);
        for(int i=0;i<150;i++){
            if(g.over) start(i);
            assert(g.kind>=first[set] && g.kind<first[set]+counts[set]);
            for(int t=0;t<i%4;t++) rotate();
            assert(fits(&g,g.x,g.y,g.turn));
            render(PLAY);
            g.y=landing();lock();
            assert(save());
            expected=g;
            memset(&g,0,sizeof g);
            assert(load() && !memcmp(&g,&expected,sizeof g-4));
        }
        start(72);
        g.kind=1;g.y=H-2;g.turn=0;
        memset(g.grid[H-1],1,W);
        memset(&g.grid[H-1][g.x],0,4);
        lock();assert(g.rows==1);
        while(cleared){render(PLAY);advance_clear(2);}
    }
    start(45);
    selection=7;
    g.prefs.font=0;g.prefs.style=0;g.prefs.board=0;
    FILE *themes_file=fopen("build/themes.raw","wb");
    for(int t=0;t<THEMES;t++){
        g.prefs.theme=t;
        for(int p=0;p<5;p++){
            g.prefs.palette=p;
            render(PLAY);render(SETTINGS);
            if(p==0) fwrite(screen,1,sizeof framebuffer,themes_file);
            assert(save() && load() && g.prefs.theme==t && g.prefs.palette==p);
        }
    }
    fclose(themes_file);
    puts("16 themes x 5 palettes passed");
    puts("14 settings, prior save upgrade and all 20 board/piece combinations passed");
    puts("Landing delay, slide, reset limit, mid-delay save and hard drop passed");
    puts("10,000 drops and reloads, line clear, corruption and failed write recovery passed");
}
