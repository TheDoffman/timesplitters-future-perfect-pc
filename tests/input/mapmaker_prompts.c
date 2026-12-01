#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include "pc_ui_layout.h"
static unsigned char memory[0x800000];
static uintptr_t g_xbox_mem_offset;
static uint32_t g_esp=0x4000;
#define WORD_AT(a) (*(uint32_t *)(memory+(uint32_t)(a)))
#define FLOAT_AT(a) (*(float *)(memory+(uint32_t)(a)))
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static int guest_writable(uint32_t a,size_t n){return a>=0x1000 && a<sizeof memory && n<=sizeof memory-a;}
static int keyboard=1,fallback,draws,alloc_fail;
static uint32_t active_menu=0x2000,hint_menu=0x2000;
static int desktop_mouse=1;
static void pc_controls_get_mouse(double *s,int *enabled,int *inverted)
{*s=1.;*enabled=desktop_mouse;*inverted=0;}
static unsigned font=7,token;
static char binding[180]="E",painted[512],rows[16][512];
static uint32_t row_colours[16];
static float panel_top,panel_x,panel_right,panel_bottom_seen;static unsigned rectangles;
static unsigned panel_tokens[4],panel_token_count;
static float painted_x,painted_y;
static int pc_prompts_keyboard_active(void){return keyboard;}
static int pc_prompts_rewrite(const char *s,char *out,size_t capacity)
{CHECK(s[0]=='\v');token=(unsigned char)s[1];if(s[2]==' ' && panel_token_count<4)panel_tokens[panel_token_count++]=token;
 snprintf(out,capacity,"[%s]%s",binding,s+2);return 1;}
static uint32_t xbox_HeapAlloc(unsigned n,unsigned align){CHECK((n==200 || n==4096) && align==4);return alloc_fail?0:n==200?0x5000:0x6000;}
typedef struct GuestRegisters {uint32_t esp;} GuestRegisters;
static void save_registers(GuestRegisters *r){r->esp=g_esp;}
static void restore_registers(const GuestRegisters *r){g_esp=r->esp;}
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float settings_row_text_top(uint32_t text){(void)text;return -12.f;}
void sub_0003FA10(void){} void sub_0003F8D0(void){} void sub_0003FCF0(void){}
void sub_00041DC0(void){} void sub_00022FF0(void){}
void sub_0003D7B0(void){} void sub_0001A2E0(void){}
void sub_000774B0(void){}
void sub_00077470(void){}
static uint32_t guest_call(void (*fn)(void),unsigned n,...)
{
    uint32_t args[5]={0};va_list ap;va_start(ap,n);
    CHECK(n<=5);for(unsigned i=0;i<n;i++)args[i]=va_arg(ap,uint32_t);va_end(ap);
    if(fn==sub_000774B0){CHECK(n==0);return hint_menu;}
    if(fn==sub_00077470){CHECK(n==1 && args[0]==WORD_AT(0x7ba26c));return active_menu;}
    if(fn==sub_0003D7B0)CHECK(0); /* footer captions are pointers, never IDs */
    if(fn==sub_0001A2E0){if(args[4]==0x14142170u){memcpy(&panel_x,&args[0],4);memcpy(&panel_top,&args[1],4);memcpy(&panel_right,&args[2],4);memcpy(&panel_bottom_seen,&args[3],4);}rectangles++;}
    if(fn==sub_0003FA10){unsigned old=font;font=args[0];return old;}
    if(fn==sub_0003FCF0){FLOAT_AT(args[0])=(float)strlen((char *)memory+args[2])*9;FLOAT_AT(args[1])=18;}
    if(fn==sub_00041DC0){
        draws++;memcpy(&painted_x,&args[0],4);memcpy(&painted_y,&args[1],4);
        CHECK(font==18 && WORD_AT(0x7e7260)==0);CHECK(FLOAT_AT(0x7e7270)<=1);
        snprintf(painted,sizeof painted,"%s",(char *)memory+args[2]);
        CHECK(draws<=16);strcpy(rows[draws-1],painted);row_colours[draws-1]=args[3];
    }
    return 0;
}
static unsigned controller_draws;
#ifdef TSFP_MAPMAKER_ICON_FIXTURE
#define TSFP_INPUT_ICONS 1
#define TSFP_CONTROLLER_ICONS 1
static short input_controller_lookup[256]={[49]=0,[50]=1,[51]=2,[52]=3};
typedef struct PcKeycapCap {int x,y,r,b,radius,arrow;uint32_t colour;int styled,icon,pressed,controller;} PcKeycapCap;
static PcKeycapCap last_controller;
static unsigned mouse_draws;
static float input_icon_cell_height=7.f,input_icon_cell_width=9.f;
static int input_icon_id(int key){return key==1?4:key==2?5:key==0x86?6:-1;}
static void input_icon_paint(const PcKeycapCap *cap)
{
    if(!cap->controller) {
        CHECK(cap->r-cap->x==18 && cap->b-cap->y==16 && cap->icon>=4 && cap->icon<=6);
        CHECK(input_icon_cell_height==14.f && input_icon_cell_width==14.f);
        mouse_draws++;return;
    }
    CHECK(cap->x==420 && cap->y==380 && cap->r==444 && cap->b==402);
    CHECK(cap->styled && !cap->pressed);
    last_controller=*cap;controller_draws++;g_esp+=4;
}
#endif
#include "pc_mapmaker_prompts.inc"
static int corner_probe;
static float corner_seen_x,corner_seen_y;
static void original(void){
    if(corner_probe){corner_seen_x=FLOAT_AT(0x7ba180);corner_seen_y=FLOAT_AT(0x7ba184);}
    fallback++;g_esp+=4;
}
static void run(unsigned button,unsigned enabled)
{
    g_esp=0x4000;WORD_AT(g_esp)=0x30af8b;WORD_AT(g_esp+4)=420;WORD_AT(g_esp+8)=380;
    WORD_AT(g_esp+12)=button;WORD_AT(g_esp+16)=enabled;
    pc_display_mapmaker_prompt(original);CHECK(g_esp==0x4004);
    CHECK(font==7 && WORD_AT(0x7e7260)==2);
    CHECK(FLOAT_AT(0x7e7270)==1 && FLOAT_AT(0x7e7280)==1);
}
static float help_rect[4];
static void help_original(void)
{
    for(unsigned i=0;i<4;i++)help_rect[i]=FLOAT_AT(g_esp+4+i*4);
    g_esp+=4;
}
int main(void)
{
    /* Other UI contracts own these header helpers; retain strict unused checks. */
    (void)pc_ui_world_begin;(void)pc_ui_world_draw;(void)pc_ui_vignette_clip;
    (void)pc_ui_hide_results_health;(void)pc_ui_full_canvas_quad;(void)pc_ui_side_anchor;
    (void)pc_ui_scale_x;(void)pc_ui_scale_y;(void)pc_ui_health_scale;(void)pc_ui_scope_mask;
    (void)pc_ui_viewfinder_x;(void)pc_ui_viewfinder_text;(void)pc_ui_noise_tile;
    (void)pc_ui_noise_steps;(void)pc_ui_rand_advance;(void)pc_ui_aim_size;
    (void)pc_ui_aim_shape;(void)pc_ui_actor_icon_shape;
    g_xbox_mem_offset=(uintptr_t)memory;WORD_AT(0x79094c)=102;
    WORD_AT(0x7e7260)=2;FLOAT_AT(0x7e7270)=FLOAT_AT(0x7e7280)=1;
    for(unsigned i=0;i<4;i++){run(i,1);CHECK(token=='1'+i && draws==(int)i+1 && !fallback);}
    CHECK(!strcmp(painted,"[E]") && painted_x>=420 && painted_x<=444 && isfinite(painted_y));
    strcpy(binding,"Page Down");run(1,1);CHECK(!strcmp(painted,"[Page Down]"));
    for(unsigned i=0;i<4;i++)run(i,0);
    CHECK(draws==5 && !fallback);
    keyboard=0;run(1,1);run(0,0);CHECK(fallback+controller_draws==2 && draws==5);
    keyboard=1;run(1,1);CHECK(draws==6 && fallback+controller_draws==2); /* switch back immediately */
    WORD_AT(0x79094c)=100;run(1,1);CHECK(fallback+controller_draws==3);WORD_AT(0x79094c)=102;
    run(4,1);CHECK(fallback+controller_draws==4);
    g_esp=0x4000;WORD_AT(g_esp)=0x1234;pc_display_mapmaker_prompt(original);CHECK(fallback+controller_draws==5);
    mapmaker_prompt_storage=0;alloc_fail=1;run(1,1);CHECK(fallback+controller_draws==6);
    /* The dedicated panel reads current descriptors, packs available actions
     * in rows, and uses canvas bounds instead of native button coordinates. */
    alloc_fail=0;strcpy(binding,"E");draws=0;
    const unsigned menu=0x2000;
    WORD_AT(0x7ba26c)=menu;
    WORD_AT(0x7844a8)=0x3000;WORD_AT(0x3238)=0xa00;
    WORD_AT(0x4e8cf0)=640;
    for(unsigned i=0;i<4;i++) {
        unsigned entry=menu+0x128+i*16;
        WORD_AT(entry)=i;WORD_AT(entry+4)=0x8000+i*256;WORD_AT(entry+8)=0;
        snprintf((char *)memory+0x8000+i*256,192,"Action %u",i);
    }
    g_esp=0x4000;WORD_AT(g_esp+4)=menu;pc_display_mapmaker_shortcuts(original);
    CHECK(draws==9 && !strcmp(rows[0],"MOUSE CONTROLS"));
    CHECK(!strcmp(rows[1],"Left click: Action 0") && !strcmp(rows[2],"Right drag: Pan map"));
    CHECK(!strcmp(rows[3],"Wheel: Zoom") && !strcmp(rows[4],"KEYBOARD"));
#ifdef TSFP_MAPMAKER_ICON_FIXTURE
    CHECK(mouse_draws==3 && input_icon_cell_height==7.f && input_icon_cell_width==9.f);
#endif
    CHECK(!strcmp(rows[5],"[E]  Action 0") && !strcmp(rows[8],"[E]  Action 3"));
    CHECK(panel_tokens[0]=='2' && panel_tokens[1]=='1' && panel_tokens[2]=='4' && panel_tokens[3]=='3');
    CHECK(WORD_AT(0x3238)==0x800); /* no stale controller-help hover */
    CHECK(panel_x==404 && panel_right==628 && panel_bottom_seen==448.f && painted_y<448.f && g_esp==0x4004 && font==7);
    CHECK(WORD_AT(0x7e7260)==2 && FLOAT_AT(0x7e7270)==1);
    /* The native no-argument painter resolves its owner through774B0. Wheel
     * ticks may leave any value in the caller's first local stack word. */
    draws=0;WORD_AT(0x4004)=0xffffffffu;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);
    CHECK(draws==9 && WORD_AT(0x4004)==0xffffffffu);
    WORD_AT(0x4004)=menu;
    /* Wide canvas: anchor to its real edge; right-side menu: move left. */
    draws=0;WORD_AT(0x4e8cf0)=1280;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);
    CHECK(panel_x==1044 && panel_right==1268);
    float enabled_top=panel_top;
    WORD_AT(menu+0x128+8)=1;draws=0;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);
    CHECK(draws==9 && panel_top==enabled_top);
    CHECK(!strcmp(rows[1],"Left click: Action 0") && !strcmp(rows[5],"[E]  Action 0"));
    CHECK(row_colours[1]==0x5f5f5f3fu && row_colours[5]==0x5f5f5f3fu);
    CHECK(row_colours[2]==0x7f7f7f7fu && row_colours[6]==0x7f7f7f7fu);
    CHECK(WORD_AT(menu+0x128+8)==1); /* painting must not enable native input */
    WORD_AT(menu+0x128+8)=0;
    /* Actual native zoom invalidates Select's action ID, keeping its caption. */
    WORD_AT(menu+0x128)=UINT32_MAX;draws=0;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);
    CHECK(draws==9 && panel_top==enabled_top);
    CHECK(!strcmp(rows[1],"Left click: Action 0") && !strcmp(rows[5],"[E]  Action 0"));
    CHECK(row_colours[1]==0x5f5f5f3fu && row_colours[5]==0x5f5f5f3fu);
    CHECK(WORD_AT(menu+0x128)==UINT32_MAX);
    WORD_AT(menu+0x178)=0x9000;draws=0;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);CHECK(draws==6); /* submenu cannot borrow Select */
    WORD_AT(menu+0x178)=0;WORD_AT(menu+0x128)=0;
    WORD_AT(0x325c)=0x02000000;draws=0;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);
    CHECK(draws==5 && !strcmp(rows[0],"KEYBOARD") && !strcmp(rows[1],"[E]  Action 0"));
    WORD_AT(0x325c)=0;
    WORD_AT(menu+0x178)=0x9000;
    FLOAT_AT(menu+0xa8)=1000;FLOAT_AT(menu+0xb0)=280;FLOAT_AT(menu+0xac)=65;FLOAT_AT(menu+0xb4)=350;
    WORD_AT(menu+0x148+8)=2;draws=0;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);
    CHECK(draws==7 && panel_x==12 && !strcmp(rows[6],"[E]  Action 3"));
    CHECK(!strcmp(rows[2],"Right click: Back"));
    FLOAT_AT(menu+0xb4)=100;FLOAT_AT(menu+0xac)=100;
    draws=0;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);CHECK(panel_x==1044);
    /* A short sky dropdown remains a menu, and its parent can obstruct both
     * corners even if the leaf lies above the help panel. */
    WORD_AT(menu+0x2c)=0xa000;WORD_AT(0xa170)=menu;
    FLOAT_AT(0xa0a8)=0;FLOAT_AT(0xa0b0)=1280;
    FLOAT_AT(0xa0ac)=60;FLOAT_AT(0xa0b4)=400;
    FLOAT_AT(menu+0xb4)=40;draws=0;g_esp=0x4000;
    pc_display_mapmaker_shortcuts(original);CHECK(draws==0 && g_esp==0x4004);
    WORD_AT(menu+0x2c)=0;
    /* Type0 leaf has its own actions/rectangle;774B0 would return its type1
     * parent. Scrolling must not switch the help owner back to that parent. */
    active_menu=0xb000;hint_menu=menu;WORD_AT(menu+0x170)=active_menu;
    WORD_AT(active_menu+0x2c)=menu;WORD_AT(active_menu+0x178)=0x9000;
    memcpy(memory+active_menu+0x128,memory+menu+0x128,64);
    WORD_AT(active_menu+0x12c)=0xb800;strcpy((char *)memory+0xb800,"Sky Select");
    FLOAT_AT(active_menu+0xa8)=1000;FLOAT_AT(active_menu+0xb0)=280;
    FLOAT_AT(active_menu+0xac)=350;FLOAT_AT(active_menu+0xb4)=40;
    draws=0;g_esp=0x4000;WORD_AT(g_esp+4)=0xffffffffu;
    pc_display_mapmaker_shortcuts(original);
    CHECK(draws==7 && panel_x==12 && !strcmp(rows[1],"Left click: Sky Select"));
    CHECK(!strcmp(rows[2],"Right click: Back"));
    active_menu=menu;WORD_AT(menu+0x170)=0;WORD_AT(g_esp)=0;
    keyboard=0;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);CHECK(fallback+controller_draws==7);
    keyboard=1;WORD_AT(0x79094c)=100;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);CHECK(fallback+controller_draws==8);
    WORD_AT(0x79094c)=102;WORD_AT(menu+0x218)=0x10;
    g_esp=0x4000;pc_display_mapmaker_shortcuts(original);CHECK(fallback+controller_draws==9);
    WORD_AT(menu+0x218)=0;mapmaker_panel_storage=0;alloc_fail=1;
    g_esp=0x4000;pc_display_mapmaker_shortcuts(original);CHECK(fallback+controller_draws==10);
#ifdef TSFP_MAPMAKER_ICON_FIXTURE
    keyboard=0;alloc_fail=0;WORD_AT(0x79094c)=102;
    for(unsigned i=0;i<4;i++)for(unsigned active=0;active<2;active++) {
        unsigned before=controller_draws;run(i,active);
        CHECK(controller_draws==before+1 && last_controller.icon==(int)i);
        CHECK(last_controller.colour==(active?0x7f7f7f7fu:0x5f5f5f3fu));
    }
    int old_fallback=fallback;unsigned old_icons=controller_draws;
    input_controller_lookup['1']=-1;run(0,1);
    CHECK(fallback==old_fallback+1 && controller_draws==old_icons);
#endif
    keyboard=0;alloc_fail=0;WORD_AT(0x79094c)=102;
    WORD_AT(0x7844a8)=0x3000;WORD_AT(0x3228)=0;WORD_AT(menu+0x218)=0;
    FLOAT_AT(0x7ba038)=6.4f;FLOAT_AT(0x7ba188)=4.8f;
    FLOAT_AT(0x7ba180)=136.5f;FLOAT_AT(0x7ba184)=3.f;
    WORD_AT(0x4004)=menu;corner_probe=1;
    const unsigned corner_widths[]={640,853,913,1280};
    for(unsigned i=0;i<4;i++) {
        WORD_AT(0x4e8cf0)=corner_widths[i];g_esp=0x4000;
        pc_display_mapmaker_shortcuts(original);
        CHECK(fabsf(corner_seen_x+92.f*6.4f-(corner_widths[i]-12.f))<.001f);
        CHECK(fabsf(corner_seen_y+71.f*4.8f+48.f+40.f-462.f)<.001f);
        CHECK(FLOAT_AT(0x7ba180)==136.5f && FLOAT_AT(0x7ba184)==3.f && g_esp==0x4004);
    }
    WORD_AT(0x3228)=1;g_esp=0x4000;pc_display_mapmaker_shortcuts(original);
    CHECK(corner_seen_x==136.5f && corner_seen_y==3.f); /* compact layout stays native */
    WORD_AT(0x3228)=0;WORD_AT(0x79094c)=102;keyboard=0;
    const unsigned help_widths[]={640,853,913,1280};
    for(unsigned i=0;i<4;i++) {
        float left=(float)help_widths[i]-140.f;
        g_esp=0x4000;WORD_AT(g_esp)=0x30b329;
        FLOAT_AT(g_esp+4)=left;FLOAT_AT(g_esp+8)=400;
        FLOAT_AT(g_esp+12)=left+16;FLOAT_AT(g_esp+16)=412;
        pc_display_mapmaker_help(help_original);
        CHECK((help_rect[0]+help_rect[2])*.5f==left+12.f);
        CHECK((help_rect[1]+help_rect[3])*.5f==411.f);
        CHECK(help_rect[2]-help_rect[0]==16 && help_rect[3]-help_rect[1]==12);
        CHECK(g_esp==0x4004 && FLOAT_AT(0x4004)==left && FLOAT_AT(0x4008)==400);
    }
    keyboard=1;g_esp=0x4000;pc_display_mapmaker_help(help_original);CHECK(help_rect[1]==400);
    keyboard=0;WORD_AT(0x3228)=1;g_esp=0x4000;
    pc_display_mapmaker_help(help_original);CHECK(help_rect[1]==400);
    WORD_AT(0x3228)=0;WORD_AT(0x4000)=0x1234;g_esp=0x4000;
    pc_display_mapmaker_help(help_original);CHECK(help_rect[1]==400);
    /* Only the two console-pointer sprites disappear: controller input,
     * disabled desktop mouse, other scenes and other sprite callers survive. */
    WORD_AT(0x79094c)=102;keyboard=1;desktop_mouse=1;
    int before_cursor=fallback;
    for(unsigned i=0;i<2;i++) {
        g_esp=0x4000;WORD_AT(g_esp)=i?0x30d079:0x30d033;
        pc_display_mapmaker_cursor_sprite(original);
        CHECK(g_esp==0x4004 && fallback==before_cursor);
    }
    keyboard=0;g_esp=0x4000;pc_display_mapmaker_cursor_sprite(original);
    CHECK(fallback==++before_cursor);
    keyboard=1;desktop_mouse=0;g_esp=0x4000;pc_display_mapmaker_cursor_sprite(original);
    CHECK(fallback==++before_cursor);
    desktop_mouse=1;WORD_AT(0x79094c)=100;g_esp=0x4000;pc_display_mapmaker_cursor_sprite(original);
    CHECK(fallback==++before_cursor);
    WORD_AT(0x79094c)=102;g_esp=0x4000;WORD_AT(g_esp)=0x1234;
    pc_display_mapmaker_cursor_sprite(original);CHECK(fallback==++before_cursor);
    puts("MapMaker keyboard/controller prompt routing passed");return 0;
}
