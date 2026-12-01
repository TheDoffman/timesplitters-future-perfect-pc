#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "pc_menu_mouse.h"
static unsigned char memory[0xA00000];
static uint32_t g_esp=0x4000;
#define WORD_AT(a) (*(uint32_t *)(memory+(uint32_t)(a)))
#define FLOAT_AT(a) (*(float *)(memory+(uint32_t)(a)))
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static int guest_writable(uint32_t a,size_t n){return a>=0x1000 && a<sizeof memory && n<=sizeof memory-a;}
static float ratio=1;
static int pc_display_wide_now(void){return ratio!=1;}
static float pc_display_hud_scale(void){return ratio;}
static int drawn_placement,calls;
static void pc_display_ui_scope(void (*fn)(void),int p,uint32_t tag){(void)tag;drawn_placement=p;fn();}
static void pc_display_ui_canvas_reset(void){drawn_placement=0;}
#include "pc_mapmaker_widescreen.inc"
static void draw(void){calls++;}
static void reset(void)
{
    memset(memory,0,sizeof memory);memset(&mapmaker_canvas,0,sizeof mapmaker_canvas);
    memset(&mapmaker_widescreen,0,sizeof mapmaker_widescreen);
    WORD_AT(0x79094c)=102;WORD_AT(0x7844a8)=0x2000;WORD_AT(0x7e71c8)=0x1000;
    WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(0x1004)=639;WORD_AT(0x1008)=320;WORD_AT(0x100c)=640;
    WORD_AT(0x1018)=479;WORD_AT(0x101c)=240;WORD_AT(0x1020)=480;
    FLOAT_AT(0x7ba180)=0;FLOAT_AT(0x7ba188)=4.8f;
    FLOAT_AT(0x7ba038)=6.4f;FLOAT_AT(0x7ba18c)=.15625f;
    for(unsigned i=0;i<4;i++)FLOAT_AT(0x7ba260+i*0x1e0+0x50)=640;
    FLOAT_AT(0x783dd8)=10;FLOAT_AT(0x783cc0)=12;FLOAT_AT(0x783de0)=20;FLOAT_AT(0x783ddc)=15;
    FLOAT_AT(0x783f2c)=32;FLOAT_AT(0x783f28)=32;FLOAT_AT(0x783dd4)=1.f/32;FLOAT_AT(0x783f20)=1.f/32;
    WORD_AT(0x783de4)=640;WORD_AT(0x783ccc)=480;
}
static void view_reset(void)
{
    /* Original 00308F40: fixed horizontal span, height from viewport ratio. */
    float w=20,h=w*480.f/WORD_AT(0x783de4);
    FLOAT_AT(0x783de0)=w;FLOAT_AT(0x783ddc)=h;
    FLOAT_AT(0x783dd8)=20-w*.5f;FLOAT_AT(0x783cc0)=19.5f-h*.5f;
    FLOAT_AT(0x783f2c)=WORD_AT(0x783de4)/w;FLOAT_AT(0x783f28)=480/h;
    FLOAT_AT(0x783dd4)=1/FLOAT_AT(0x783f2c);FLOAT_AT(0x783f20)=1/FLOAT_AT(0x783f28);
}
static void near(float a,float b){CHECK(fabsf(a-b)<.003f);}
static int ui_placement,preview_places;
static uint32_t ui_tag;
void sub_00022FF0(void){}
void sub_0001C5D0(void){calls++;}
void sub_000774B0(void){}
static uint32_t active_menu;
typedef struct GuestRegisters {uint32_t esp;} GuestRegisters;
static void save_registers(GuestRegisters *r){r->esp=g_esp;}
static void restore_registers(const GuestRegisters *r){g_esp=r->esp;}
static uint32_t guest_call(void (*fn)(void),unsigned n,...)
{
    if(fn==sub_000774B0){CHECK(n==0);return active_menu;}
    CHECK(mapmaker_canvas_preview_depth==1);
    if(fn==sub_0001C5D0){CHECK(n==1);return 0;}
    CHECK(fn==sub_00022FF0 && n==0);
    if(!active_menu)CHECK(WORD_AT(0x7004)==72); /* flush before restoring the cached viewport */
    return 0;
}
static void ui_place(int placement,uint32_t tag)
{
    if(!preview_places++) {
        CHECK(placement==1 && tag==0x0032dba0 && mapmaker_canvas_preview_depth==1);
        CHECK(!mapmaker_canvas_draw_active());
    } else {
        CHECK(placement==0 && tag==123 && !mapmaker_canvas_preview_depth);
        CHECK(mapmaker_canvas_draw_active());
    }
    ui_placement=placement;ui_tag=tag;
}
/* PREVIEW_SCOPE_WRAPPER */
static void preview_draw(void)
{
    CHECK(!mapmaker_canvas_draw_active() && pc_mapmaker_canvas_active());
    near(FLOAT_AT(0x55fa40),1.5f);
    CHECK(WORD_AT(0x7004)==72 && WORD_AT(0x7008)==372);
    CHECK(WORD_AT(0x7014)==72 && WORD_AT(0x7018)==372);
    CHECK(WORD_AT(0x701c)==70 && WORD_AT(0x7020)==105);
    CHECK(WORD_AT(0x700c)==70 && WORD_AT(0x7010)==105);
    CHECK(WORD_AT(0x700c)<=WORD_AT(0x701c) && WORD_AT(0x7010)<=WORD_AT(0x7020));
    /* Contained4:3 image (within one GPU X pixel), exact frame clip/centre. */
    near(FLOAT_AT(g_esp+0x100),288.f); /* unrelated caller state */
    near(WORD_AT(0x7004)*2560.f/640.f,144.f*2560.f/1280.f);
    near(WORD_AT(0x701c)*2560.f/640.f,140.f*2560.f/1280.f);
    near((WORD_AT(0x700c)*2560.f/640.f)/(WORD_AT(0x7010)*960.f/480.f),4.f/3.f);
    g_esp+=4;
}
static void picker_draw(void)
{
    unsigned w=mapmaker_canvas.width;
    float native_center=(float)(w-(w/2-1)/2+3);
    CHECK(!mapmaker_canvas_draw_active());
    CHECK(WORD_AT(0x7004)>320 && WORD_AT(0x7004)<640);
    CHECK(fabsf(WORD_AT(0x7004)*(float)w/640.f-native_center)<2.f);
    CHECK(WORD_AT(0x7004)==WORD_AT(0x7014));
    CHECK(fabsf(WORD_AT(0x700c)*(float)w/640.f-180.f)<2.f);
    CHECK(WORD_AT(0x7010)==135 && WORD_AT(0x7020)==300);
    near(FLOAT_AT(0x55fa40),.75f*(float)w/640.f);
    g_esp+=4;
}
static void frame_draw(void)
{
    CHECK(WORD_AT(g_esp+4)==64 && WORD_AT(g_esp+8)==315);
    CHECK(WORD_AT(g_esp+12)==224 && WORD_AT(g_esp+16)==430);
    g_esp+=4;
}
static void preview_fallback(void){calls++;g_esp+=4;}
static void layout_set(void)
{
    /* Original 00080EA0 recomputes these even after the canvas tick. */
    FLOAT_AT(0x7ba180)=FLOAT_AT(g_esp+4);
    FLOAT_AT(0x7ba038)=(FLOAT_AT(g_esp+12)-FLOAT_AT(g_esp+4))*.01f;
    FLOAT_AT(0x7ba18c)=1.f/FLOAT_AT(0x7ba038);
    g_esp+=4; /* translated RET: caller arguments stay at the original frame */
}
static void widgets_seed(void)
{
    FLOAT_AT(0x4785cc)=55.f;
    for(unsigned i=0;i<10;i++) {
        uint32_t w=0x778a00+i*0x48;
        WORD_AT(w)=i%2+1;
        FLOAT_AT(w+4)=640.f+i;FLOAT_AT(w+0xc)=100.f+i;
        FLOAT_AT(w+0x14)=700.f+i;FLOAT_AT(w+0x1c)=352.f;
        FLOAT_AT(w+0x34)=i%2?.5625f:.0625f;
        float t=sqrtf(FLOAT_AT(w+0x34));
        FLOAT_AT(w+0x24)=(i%2?700.f:640.f)+i+(100.f-(i%2?700.f:640.f))*t;
        for(unsigned o=8;o<0x48;o+=4)
            if(o!=0xc && o!=0x14 && o!=0x1c && o!=0x24 && o!=0x34)WORD_AT(w+o)=0x3e800000u+o;
    }
    FLOAT_AT(0x778a04)=640.f;
}
static void widgets_check(const unsigned char *before,float dw,float dx)
{
    static const float coeff[10][4]={
        {1,1,1,0},{1,1,1,0},{0,0,0,0},{1,1,1,0},{1,1,1,0},
        {0,0,0,0},{1,1,1,0},{0,0,0,0},{1,0,1,0},{0,0,0,0}};
    static const float origin[10][4]={
        {0,-1,-1,1},{0,-1,-1,1},{-1,0,0,1},{0,-1,-1,1},{0,-1,-1,1},
        {-1,0,0,1},{0,-1,-1,1},{0,0,0,0},{0,0,0,0},{0,0,0,1}};
    for(unsigned i=0;i<10;i++) {
        uint32_t w=0x778a00+i*0x48;
        float delta[4];for(unsigned k=0;k<4;k++)delta[k]=coeff[i][k]*dw+origin[i][k]*dx;
        for(unsigned o=0;o<0x48;o+=4) {
            uint32_t old;float f;memcpy(&old,before+i*0x48+o,4);memcpy(&f,&old,4);
            if(o==4)near(FLOAT_AT(w+o),f+delta[0]);
            else if(o==0xc)near(FLOAT_AT(w+o),f+delta[1]);
            else if(o==0x14)near(FLOAT_AT(w+o),f+delta[2]);
            else if(o==0x1c)near(FLOAT_AT(w+o),f+delta[3]);
            else if(o==0x24 && i!=9) {
                float from=i%2?delta[2]:delta[0],t=i%2?.75f:.25f;
                near(FLOAT_AT(w+o),f+from+(delta[1]-from)*t);
            } else CHECK(WORD_AT(w+o)==old);
        }
    }
}
int main(void)
{
    const unsigned shapes[][2]={{1920,1080},{3840,2160},{2560,1080},{3440,1440},{5120,1440},{1536,869}};
    for(unsigned i=0;i<sizeof shapes/sizeof *shapes;i++) {
        reset();float W=(float)shapes[i][0],H=(float)shapes[i][1];ratio=4*H/(3*W);
        pc_mapmaker_grid_view(draw);
        CHECK(mapmaker_canvas.active && drawn_placement==3);
        unsigned cw=WORD_AT(0x4e8cf0);CHECK(cw==(unsigned)floorf(480*W/H+.5f));
        float camera_factor=W*3.f/(H*4.f);
        near(pc_mapmaker_canvas_camera_factor(camera_factor,4.f/3.f),camera_factor);
        near(pc_mapmaker_canvas_camera_factor(camera_factor,W/H),1.f);
        near(pc_mapmaker_canvas_camera_factor(camera_factor,0.f),camera_factor);
        near(pc_mapmaker_canvas_camera_factor(camera_factor,INFINITY),camera_factor);
        WORD_AT(0x1000)=10;
        near(pc_mapmaker_canvas_camera_factor(camera_factor,W/H),camera_factor);WORD_AT(0x1000)=0;
        near(FLOAT_AT(0x7ba038),6.4f);near(FLOAT_AT(0x7ba18c),1.f/6.4f);
        near(FLOAT_AT(0x7ba180)+50.f*FLOAT_AT(0x7ba038),(float)cw*.5f);
        near(FLOAT_AT(0x7ba180),((float)cw-640.f)*.5f);
        FLOAT_AT(g_esp+4)=0;FLOAT_AT(g_esp+8)=0;FLOAT_AT(g_esp+12)=640;FLOAT_AT(g_esp+16)=480;
        uint32_t layout_frame=g_esp;pc_mapmaker_canvas_layout(layout_set);
        near(FLOAT_AT(0x7ba038),6.4f);near(FLOAT_AT(0x7ba180),((float)cw-640.f)*.5f);
        CHECK(g_esp==layout_frame+4);near(FLOAT_AT(layout_frame+4),0);near(FLOAT_AT(layout_frame+12),640);
        FLOAT_AT(g_esp+4)=100;FLOAT_AT(g_esp+8)=240;FLOAT_AT(g_esp+12)=300;FLOAT_AT(g_esp+16)=480;
        pc_mapmaker_canvas_layout(layout_set);near(FLOAT_AT(0x7ba180),100);near(FLOAT_AT(0x7ba038),2);
        FLOAT_AT(g_esp+4)=0;FLOAT_AT(g_esp+8)=0;FLOAT_AT(g_esp+12)=640;FLOAT_AT(g_esp+16)=480;
        pc_mapmaker_canvas_layout(layout_set); /* restore the full menu origin */
        /* A viewport squeeze cannot widen GPU clipping. Both shader paths
         * must normalize the expanded canvas before clipping, and scissor
         * coordinates must use the same width. Preserve half-pixel offsets. */
        CHECK(pc_ui_canvas_hint(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG|cw));
        CHECK(pc_ui_canvas_hint(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG));
        CHECK(!pc_ui_canvas_hint(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG|17));
        near(pc_ui_canvas_width(cw,640,0),640);near(pc_ui_canvas_width(0,640,1),640);
        float scale[4]={320,-240,1,1},offset[4]={319.5f,239.5f,0,0};
        pc_ui_canvas_screen(scale,offset,640,(float)cw);
        for(unsigned edge=0;edge<2;edge++) {
            float x=edge?(float)cw-1.f:0.f;
            float clip=(x-offset[0])/scale[0];
            CHECK(clip>=-1.f && clip<=1.f);
            near(clip,(x+.5f)*2.f/cw-1.f); /* fixed-function projection */
            near((clip+1.f)*W*.5f,(x+.5f)*W/cw); /* full viewport */
        }
        near((float)cw*(W/640.f)*(640.f/cw),W); /* scissor right edge */
        CHECK(WORD_AT(0x100c)==cw && WORD_AT(0x1004)==cw-1);
        near(FLOAT_AT(0x783f2c),32);near(FLOAT_AT(0x783dd8)+FLOAT_AT(0x783de0)*.5f,20);
        CHECK(mapmaker_canvas_placement(0)==1 && mapmaker_canvas_placement(2)==1 && mapmaker_canvas_placement(1)==1);
        pc_mapmaker_canvas_view(view_reset);near(FLOAT_AT(0x783ddc),15);near(FLOAT_AT(0x783f28),32);
        near(FLOAT_AT(0x783f2c),32);near(FLOAT_AT(0x783cc0)+FLOAT_AT(0x783ddc)*.5f,19.5f);
        /* Full output is reachable; projection and picking are inverse, with
         * equal physical cell sizes. Check the edge/corner and HUD mappings. */
        for(unsigned j=0;j<5;j++) {
            float hx=W*(.01f+.245f*j),hy=H*.6f,gx,gy;
            PcMenuPointer p={hx,hy,W,H,1,0,0,0};
            CHECK(pc_menu_mouse_canvas_position(p,W/H,(float)cw,480,&gx,&gy));
            near(gx*(W/cw),hx);near(gy*(H/480.f),hy);
            float cell=FLOAT_AT(0x783dd8)+gx*FLOAT_AT(0x783dd4);
            near((cell-FLOAT_AT(0x783dd8))*FLOAT_AT(0x783f2c),gx);
            /* Selected output inside a differently shaped client window. */
            p.width=W+200;p.x=hx+100;
            CHECK(pc_menu_mouse_canvas_position(p,W/H,(float)cw,480,&gx,&gy));near(gx*(W/cw),hx);
            p.x=50;CHECK(!pc_menu_mouse_canvas_position(p,W/H,(float)cw,480,&gx,&gy));
            p.width=W;p.height=H+200;p.x=hx;p.y=hy+100;
            CHECK(pc_menu_mouse_canvas_position(p,W/H,(float)cw,480,&gx,&gy));near(gy*(H/480.f),hy);
        }
        /* Repeated ticks must not accumulate expansion. */
        float left=FLOAT_AT(0x783dd8);mapmaker_canvas_tick();mapmaker_canvas_tick();near(left,FLOAT_AT(0x783dd8));
        /* The menu dispatcher and grid alternate full views. A transient
         * cropped child must not reset canvas input between those draws. */
        memcpy(memory+0x3000,memory+0x1000,0x24);
        WORD_AT(0x3004)=639;WORD_AT(0x3008)=320;WORD_AT(0x300c)=640;
        WORD_AT(0x7e71c8)=0x3000;mapmaker_canvas_tick();
        CHECK(pc_mapmaker_canvas_active() && WORD_AT(0x300c)==cw && WORD_AT(0x100c)==cw);
        WORD_AT(0x3000)=20;mapmaker_canvas_tick();CHECK(pc_mapmaker_canvas_active());
        WORD_AT(0x3000)=0;WORD_AT(0x7e71c8)=0x1000;mapmaker_canvas_tick();
        /* A live aspect change preserves vertical zoom and the world centre. */
        ratio=.5f;mapmaker_canvas_tick();CHECK(WORD_AT(0x4e8cf0)==1280);near(FLOAT_AT(0x783f2c),32);
        near(FLOAT_AT(0x783dd8)+FLOAT_AT(0x783de0)*.5f,20);
        /* Preview restores the authored canvas before the 3D camera uses it. */
        WORD_AT(0x225c)=0x2000000;mapmaker_canvas_tick();
        CHECK(!mapmaker_canvas.active && WORD_AT(0x4e8cf0)==640 && WORD_AT(0x100c)==640);
        near(pc_mapmaker_canvas_camera_factor(camera_factor,W/H),camera_factor);
        CHECK(WORD_AT(0x300c)==640);
        CHECK(drawn_placement==0);
        near(FLOAT_AT(0x783de0),20);near(FLOAT_AT(0x7ba180),0);
        near(FLOAT_AT(0x7ba038),6.4f);near(FLOAT_AT(0x7ba18c),.15625f);
        for(unsigned k=0;k<4;k++)near(FLOAT_AT(0x7ba260+k*0x1e0+0x50),640);
    }
    /* Real initializer records: right/left anchors, variable widths and both
     * animation directions survive resize without advancing clocks or focus. */
    reset();widgets_seed();unsigned char original_widgets[0x2d0];
    memcpy(original_widgets,memory+0x778a00,sizeof original_widgets);
    ratio=.5f;mapmaker_canvas_tick();widgets_check(original_widgets,640,320);
    mapmaker_canvas_tick();widgets_check(original_widgets,640,320);
    ratio=.75f;mapmaker_canvas_tick();widgets_check(original_widgets,213,106.5f);
    ratio=1;mapmaker_canvas_tick();CHECK(!memcmp(original_widgets,memory+0x778a00,sizeof original_widgets));
    /* Reinitialization supplies a fresh basis; no stale host width cache. */
    ratio=.5f;mapmaker_canvas_tick();widgets_seed();mapmaker_canvas_tick();
    widgets_check(original_widgets,640,320);
    WORD_AT(0x225c)=0x2000000;mapmaker_canvas_tick();
    CHECK(!memcmp(original_widgets,memory+0x778a00,sizeof original_widgets));
    WORD_AT(0x79094c)=100;mapmaker_canvas_widgets(1280);
    CHECK(!memcmp(original_widgets,memory+0x778a00,sizeof original_widgets));
    /* The world-space tile preview uses the frame edges left by30CCD0,
     * scopes away the expanded2D canvas, then restores viewport/placement. */
    reset();ratio=.5f;mapmaker_canvas_tick();WORD_AT(0x778d34)=0x7000;FLOAT_AT(0x55fa40)=.75f;
    for(unsigned i=0;i<12;i++)WORD_AT(0x7004+i*4)=100+i;
    unsigned char preview_before[48];memcpy(preview_before,memory+0x7004,48);
    for(unsigned branch=0;branch<2;branch++) {
        g_esp=0x4000;WORD_AT(g_esp)=branch?0x311705:0x3116b2;
        WORD_AT(g_esp+4)=64;WORD_AT(g_esp+8)=330;
        WORD_AT(g_esp+12)=224;WORD_AT(g_esp+16)=430;FLOAT_AT(g_esp+0x100)=288;
        WORD_AT(g_esp)=branch?0x311700:0x3116ad;
        pc_mapmaker_tile_frame(frame_draw);
        g_esp=0x4000;WORD_AT(g_esp)=branch?0x311705:0x3116b2;
        ui_placement=0;ui_tag=123;preview_places=0;
        pc_mapmaker_tile_preview(preview_draw);
        CHECK(preview_places==2 && g_esp==0x4004);near(FLOAT_AT(0x55fa40),.75f);
        CHECK(!memcmp(preview_before,memory+0x7004,48));
    }
    g_esp=0x4000;WORD_AT(g_esp)=0x1234;preview_places=0;
    pc_mapmaker_tile_preview(preview_fallback);CHECK(!preview_places && g_esp==0x4004);
    g_esp=0x4000;WORD_AT(g_esp)=0x3116b2;WORD_AT(g_esp+12)=32;
    pc_mapmaker_tile_preview(preview_fallback);CHECK(!preview_places);
    g_esp=0x4000;WORD_AT(0x79094c)=100;WORD_AT(g_esp+12)=224;
    pc_mapmaker_tile_preview(preview_fallback);CHECK(!preview_places);
    /* Frame shape and bottom anchor are independent of output aspect. */
    for(unsigned i=0;i<sizeof shapes/sizeof shapes[0];i++) {
        reset();ratio=(4.f/3.f)/((float)shapes[i][0]/shapes[i][1]);mapmaker_canvas_tick();
        g_esp=0x4000;WORD_AT(g_esp)=0x3116ad;
        WORD_AT(g_esp+4)=64;WORD_AT(g_esp+8)=370;
        WORD_AT(g_esp+12)=224;WORD_AT(g_esp+16)=430;
        mapmaker_canvas_preview_frame(g_esp);
        CHECK(WORD_AT(g_esp+8)==315 && WORD_AT(g_esp+16)==430);
        WORD_AT(g_esp)=0x1234;WORD_AT(g_esp+8)=370;
        mapmaker_canvas_preview_frame(g_esp);CHECK(WORD_AT(g_esp+8)==370);
        WORD_AT(g_esp)=0x3116ad;mapmaker_canvas.active=0;
        mapmaker_canvas_preview_frame(g_esp);CHECK(WORD_AT(g_esp+8)==370);
    }
    reset();ratio=1;mapmaker_canvas_tick();CHECK(!mapmaker_canvas.active && WORD_AT(0x4e8cf0)==640);
    reset();ratio=1.5f;mapmaker_canvas_tick();CHECK(!mapmaker_canvas.active);
    reset();ratio=.75f;WORD_AT(0x79094c)=100;mapmaker_canvas_tick();CHECK(!mapmaker_canvas.active);
    reset();ratio=.75f;mapmaker_canvas_tick();WORD_AT(0x4e8cf0)=777;WORD_AT(0x79094c)=101;
    mapmaker_canvas_tick();CHECK(WORD_AT(0x4e8cf0)==777); /* never overwrite another owner's state */
    /* Picker uses a different call path from the root HUD and may keep its
     * native640-wide cache across resizes. Each draw must fit the right panel
     * without changing that animation cache or the enclosing projection. */
    const unsigned picker_widths[]={853,913,1280};
    for(unsigned i=0;i<3;i++)for(unsigned cached=0;cached<2;cached++) {
        reset();mapmaker_canvas.active=1;mapmaker_canvas.width=picker_widths[i];
        WORD_AT(0x4e8cf0)=picker_widths[i];WORD_AT(0x778d34)=0x7000;WORD_AT(0x7000)=1;
        unsigned cached_width=cached?picker_widths[i]:640;
        WORD_AT(0x7004)=WORD_AT(0x7014)=cached_width-(cached_width/2-1)/2+3;
        WORD_AT(0x7008)=WORD_AT(0x7018)=240;
        WORD_AT(0x700c)=180;WORD_AT(0x7010)=180*480/cached_width;
        WORD_AT(0x701c)=cached_width/2-1;WORD_AT(0x7020)=300;
        unsigned char original_view[32];memcpy(original_view,memory+0x7004,32);
        active_menu=0x6000;WORD_AT(active_menu+4)=0x52ddfc;
        FLOAT_AT(0x55fa40)=.75f;g_esp=0x4000;WORD_AT(g_esp)=0x7b123;
        ui_placement=0;ui_tag=123;preview_places=0;
        pc_mapmaker_tile_preview(picker_draw);
        CHECK(preview_places==2 && g_esp==0x4004);
        CHECK(!memcmp(original_view,memory+0x7004,32));near(FLOAT_AT(0x55fa40),.75f);
        WORD_AT(active_menu+4)=0x52ea38;g_esp=0x4000;preview_places=0;
        pc_mapmaker_tile_preview(preview_fallback);CHECK(!preview_places);
    }
    active_menu=0;
    puts("responsive mapmaker canvas ok");return 0;
}
