#define RECOMP_TLS _Thread_local
#define TSFP_MENU_MOUSE_TEST
#include "pc_menu_mouse.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1); } } while(0)
static uint32_t memory[0x800000/4],g_esp,g_ebx,g_esi,g_ebp,g_edi,g_ecx,g_edx,g_eax;
static intptr_t g_xbox_mem_offset;
#define WORD_AT(a) (*(uint32_t *)((uintptr_t)(a)+g_xbox_mem_offset))
typedef struct GuestRegisters { uint32_t sp,c,d,di; } GuestRegisters;
static void save_registers(GuestRegisters *r) { r->sp=g_esp;r->c=g_ecx;r->d=g_edx;r->di=g_edi; }
static void restore_registers(GuestRegisters *r) { g_esp=r->sp;g_ecx=r->c;g_edx=r->d;g_edi=r->di; }
static int guest_writable(uint32_t p,unsigned n) { return p>=0x1000 && p<sizeof memory && n<=sizeof memory-p; }
void pc_controls_text_mode(uint32_t owner) {(void)owner;}
unsigned pc_controls_text_event(uint32_t owner) {(void)owner;return 0;}
void sub_0007DB20(void) {} void sub_0007C410(void) {}
void sub_0007C300(void) {} void sub_0007C390(void) {}
void sub_0007C4F0(void) {} void sub_0007CDE0(void) {}
void sub_000746D0(void) {} void sub_0007CCA0(void) {}
void sub_00071940(void) {} void sub_0003DFA0(void) {}
#include "mapmaker_area_stubs.h"
uint32_t xbox_HeapAlloc(uint32_t size,uint32_t alignment) { (void)size;(void)alignment;return 0; }
static PcMenuPointer cursor;
static int active=1,mode,original_calls,selections;
static int centered_controls;
static int controls_font_menu(uint32_t menu){return centered_controls && menu==0x2000;}
static uint32_t navigation;
static void settings_tabs_footer(uint32_t menu) {(void)menu;}
static void settings_tabs_footer_style(uint32_t menu,uint32_t sx,uint32_t sy,uint32_t colour) {(void)menu;(void)sx;(void)sy;(void)colour;}
static int closed_pause,in_dispatch,changed_tab;
static unsigned long long tick=1000;
#ifdef _WIN32
#include <windows.h>   /* declared once here (the imported-music player includes it too) */
#endif
static unsigned long long menu_test_tick64(void) {return tick;}
#define GetTickCount64() menu_test_tick64()
static int footer_enabled=1,measure_profile;
static int profile_keyboard=1;
static int pc_prompts_keyboard_active(void) {return profile_keyboard;}
static uint32_t early_action,early_held,early_source;
static unsigned shape_w=16,shape_h=9;
static unsigned music_previews,sound_previews,sensitivity_previews;
static unsigned slider_fov;
static void menu_slider_weapon_fov_pointer(float x,float left,float width) { (void)x;(void)left;(void)width; }
static void menu_slider_crosshair_pointer(float x,float left,float width) { (void)x;(void)left;(void)width; }
static void menu_slider_fov_pointer(float x,float left,float width)
{ slider_fov=40+pc_menu_slider_value(x,left,width,60); }
static unsigned slider_mix_index,slider_mix_value;
static void menu_slider_audio_mix_pointer(unsigned i,float x,float left,float width)
{slider_mix_index=i;slider_mix_value=pc_menu_slider_value(x,left,width,100);}
static unsigned slider_keyboard;
static void menu_slider_keyboard_pointer(float x,float left,float width)
{ slider_keyboard=pc_menu_slider_value(x,left,width,1000); }
static unsigned character_previews;
void sub_002C4310(void) {}
void sub_00045390(void) {mode=15;}
void sub_00045820(void) {mode=16;}
void sub_00045C60(void) {mode=13;}
void sub_00021780(void) {mode=14;}
void sub_00074720(void) {mode=17;}
void sub_00071A60(void) {mode=18;}
static uint32_t audio_menu_active=1,audio_focus;
static PcMenuPointer pc_controls_menu_pointer(void) { PcMenuPointer p=cursor;cursor.wheel=0;return p; }
static PcMenuPointer pc_controls_menu_hover_pointer(void) { return cursor; }
static void pc_controls_menu_mode(int on) { mode=on; }
static void pc_controls_mapmaker_pointer(int on) { (void)on; }
static void pc_controls_mapmaker_row_press(void) {}
static void pc_controls_mapmaker_editor(int on) { (void)on; }
static void pc_controls_mapmaker_zoom(int n) { (void)n; }
static void pc_controls_mapmaker_pulse(int b) { (void)b; }
static int pc_controls_mapmaker_table_key(void) { return 0; }
void d3d8_display_output_shape(unsigned w,unsigned h,unsigned *sw,unsigned *sh)
{ (void)w;(void)h;*sw=shape_w;*sh=shape_h; }
void sub_00074760(void) { mode=5; }
void sub_00076EF0(void) { mode=6; }
void sub_00076510(void) {mode=7;}
void sub_0003FCF0(void) {mode=8;}
void sub_002E6D40(void) {mode=9;}
void sub_00079860(void) {mode=10;}
void sub_002E49F0(void) {mode=11;}
void sub_002E4A30(void) {mode=12;}
static uint32_t guest_call(void (*fn)(void),unsigned n,...)
{
    va_list ap; uint32_t menu,item;
    if(fn==sub_002C4310) {CHECK(n==1 && g_edx==0);WORD_AT(0x78a140)=g_ecx;WORD_AT(0x78a144)=g_edi;++character_previews;return 0;}
    if(fn==sub_00045390) {CHECK(n==1);return 0;}
    if(fn==sub_00045820) {CHECK(n==1);++sensitivity_previews;return 0;}
    if(fn==sub_00045C60) {CHECK(n==0);++music_previews;return 0;}
    if(fn==sub_00021780) {CHECK(n==1);++sound_previews;return 0;}
    if(fn==sub_00074720) {CHECK(n==1);return audio_menu_active;}
    if(fn==sub_00071A60) {CHECK(n==1);return audio_focus;}
    if(fn==sub_002E49F0) {CHECK(n==0);return 0;}
    if(fn==sub_002E4A30) {CHECK(n==0);return 3;}
    va_start(ap,n);menu=va_arg(ap,uint32_t);
    if(fn==sub_00079860) {
        CHECK(!in_dispatch && n==3 && menu==WORD_AT(0x761bbc));
        uint32_t target=va_arg(ap,uint32_t);
        CHECK(va_arg(ap,uint32_t)==UINT32_MAX);
        WORD_AT(WORD_AT(menu+0x170)+4)=target;++changed_tab;
        va_end(ap);return 0;
    }
    if(fn==sub_002E6D40) {
        CHECK(!in_dispatch && n==1 && menu==0);
        WORD_AT(WORD_AT(0x761c48))&=~0x101u;++closed_pause;
        va_end(ap);return 0;
    }
    if(fn==sub_00074760) { va_end(ap); return active; }
    if(fn==sub_00076510) {va_end(ap);return footer_enabled;}
    if(fn==sub_0003FCF0) {
        uint32_t height=va_arg(ap,uint32_t);
        float width=98.f,h=18.f;
        uint32_t text=va_arg(ap,uint32_t);
        if(measure_profile) width=(float)strlen((const char *)&WORD_AT(text))*5.f;
        memcpy(&WORD_AT(menu),&width,4);memcpy(&WORD_AT(height),&h,4);
        va_end(ap);return 0;
    }
    CHECK(fn==sub_00076EF0 && n==2);
    item=va_arg(ap,uint32_t);va_end(ap);
    WORD_AT(menu+0x198)=item; ++selections; return 0;
}
#include "menu_guest_region.h"
/* The widescreen editor scope (pc_mapmaker_widescreen.inc) needs the display
 * layer, which this fixture does not compile: a 4:3 display, no rescoping. */
int pc_display_wide_now(void) { return 0; }
float pc_display_hud_scale(void) { return 1.f; }
void pc_display_ui_canvas_reset(void) {}
void pc_display_ui_scope(void (*original)(void),int placement,uint32_t tag) { (void)placement;(void)tag;original(); }
static unsigned video_click_sounds;
static void menu_video_click_sound(uint32_t menu,uint32_t item)
{(void)menu;(void)item;++video_click_sounds;}
static unsigned video_tab_polls,video_tab_flushes;
static int menu_video_tabs_poll(uint32_t menu) {(void)menu;video_tab_polls++;return 0;}
static void menu_video_tabs_flush(void) {CHECK(!in_dispatch);video_tab_flushes++;}
static void online_opening_tick(void) {} /* Lifecycle is covered by fov_settings.c. */
static unsigned online_refresh_clicks;
static void native_multiplayer_refresh_click(uint32_t menu) {CHECK(menu);online_refresh_clicks++;}
#include "pc_menu_mouse_guest.inc"
static void original(void) { ++original_calls;WORD_AT(WORD_AT(g_esp+4)+0xc4)|=navigation;g_esp+=4; }
static unsigned settings_sample_mask;
static void settings_sample(void)
{
    uint32_t menu=WORD_AT(g_esp+4);settings_sample_mask=WORD_AT(menu+0x3c);
    /* Native 73870 iterates logical-player bits; 42760 maps through 6B93C0. */
    WORD_AT(menu+0xc4)=0;
    for(unsigned p=0;p<4;p++)if(settings_sample_mask&(1u<<p))
        WORD_AT(menu+0xc4)|=WORD_AT(0x6b93e0+WORD_AT(0x6b93c0+p*4)*0x3c);
    g_esp+=4;
}
static void settings_owner_tests(void)
{
    uint32_t menu=0x7000,history=0x9000;
    WORD_AT(0x79094c)=101;WORD_AT(0x5236c4)=2;WORD_AT(0x78ad34)=1;
    WORD_AT(0x6b93c0)=0;WORD_AT(0x6b93c4)=2;
    WORD_AT(menu+4)=0x523910;WORD_AT(menu+0x38)=0;WORD_AT(menu+0x3c)=1;
    WORD_AT(0x6b93e0)=1;WORD_AT(0x6b93e0+2*0x3c)=2;
    g_esp=0x1000;WORD_AT(g_esp+4)=menu;pc_display_menu_mouse_input(settings_sample);
    CHECK(settings_sample_mask==3 && WORD_AT(menu+0xc4)==3 && WORD_AT(menu+0x3c)==1);
    CHECK(WORD_AT(menu+0x38)==0); /* never move native menu/profile ownership */
    /* Arbitrary settings descendants inherit the selected player's input. */
    WORD_AT(menu+4)=0x524a40;WORD_AT(0x7ba264)=history;
    WORD_AT(history)=2;WORD_AT(history+4)=0x5236dc;WORD_AT(history+8)=0x523910;
    g_esp=0x1000;pc_display_menu_mouse_input(settings_sample);
    CHECK(settings_sample_mask==3 && WORD_AT(menu+0xc4)==3);
    /* Returning to main restores P1 despite a stale selected-profile value. */
    WORD_AT(menu+4)=0x5236dc;WORD_AT(history)=0;
    g_esp=0x1000;pc_display_menu_mouse_input(settings_sample);
    CHECK(settings_sample_mask==1 && WORD_AT(menu+0xc4)==1);
    /* The same route covers P3/P4, independent of physical port order. */
    WORD_AT(menu+4)=0x523910;WORD_AT(0x5236c4)=4;
    for(unsigned player=2;player<4;player++) {
        WORD_AT(0x78ad34)=player;WORD_AT(0x6b93c0+player*4)=1;
        WORD_AT(0x6b93e0+0x3c)=4;
        g_esp=0x1000;pc_display_menu_mouse_input(settings_sample);
        CHECK(settings_sample_mask==(1u|(1u<<player)) && WORD_AT(menu+0xc4)==5);
    }
    WORD_AT(menu+4)=0x523910;WORD_AT(0x79094c)=50;
    g_esp=0x1000;pc_display_menu_mouse_input(settings_sample);CHECK(settings_sample_mask==1);
    WORD_AT(0x79094c)=101;WORD_AT(0x78ad34)=4;
    g_esp=0x1000;pc_display_menu_mouse_input(settings_sample);CHECK(settings_sample_mask==1);
}
static void dispatch(void)
{
    uint32_t menu=WORD_AT(g_esp+4);
    uint32_t frame=g_esp;
    ++in_dispatch;
    pc_display_menu_mouse_input(original);
    early_action=WORD_AT(menu+0xc4)&0xf0u;early_held=WORD_AT(menu+0xc8);
    early_source=WORD_AT(WORD_AT(0x76b0fc)?0x6b94d8:0x6b93e0);
    g_esp=frame;
    pc_display_menu_mouse(original);
    /* The profile callback scans raw pad edges to choose a controller.
       Menu flags without this edge would select mapping[-1]. */
    if(WORD_AT(menu+0xc4)&0x10) CHECK(WORD_AT(WORD_AT(0x76b0fc)?0x6b94d8:0x6b93e0)&0x80);
    --in_dispatch;
}
static void run(uint32_t menu)
{
    uint32_t pressed=WORD_AT(0x6b93e0),network_pressed=WORD_AT(0x6b94d8);
    unsigned polls=video_tab_polls,flushes=video_tab_flushes;
    WORD_AT(menu+0xc4)=WORD_AT(menu+0xc8)=0;
    g_esp=0x1000;WORD_AT(g_esp+4)=menu;
    pc_display_menu_mouse_dispatch(dispatch);CHECK(g_esp==0x1004);
    CHECK(video_tab_polls==polls+1 && video_tab_flushes==flushes+1);
    CHECK(WORD_AT(0x6b94d8)==network_pressed);
    CHECK(WORD_AT(0x6b93e0)==pressed); /* source edge never escapes dispatch */
}
static void parent_dispatch(void)
{
    uint32_t frame=g_esp,root=WORD_AT(g_esp+4);
    ++in_dispatch;
    g_esp=0x1600;WORD_AT(g_esp+4)=WORD_AT(root+0x170);
    pc_display_menu_mouse_dispatch(dispatch);
    CHECK(WORD_AT(WORD_AT(0x761c48))&1); /* parent still uses this menu */
    --in_dispatch;g_esp=frame+4;
}
static unsigned hovered;
static void footer_draw(void)
{
    uint32_t frame=g_esp;
    for(g_esi=0;g_esi<4;g_esi++) {
        g_esp=0x1800;WORD_AT(g_esp)=0x767e4;
        FLOAT_AT(g_esp+4)=80.f+110.f*(float)g_esi;
        FLOAT_AT(g_esp+8)=430.f;WORD_AT(g_esp+12)=0x6000;
        if(menu_mouse_footer_text()) hovered|=1u<<g_esi;
    }
    g_esp=frame+4;
}
static void capture_footer(uint32_t menu)
{
    g_esp=0x1000;WORD_AT(g_esp+4)=menu;
    hovered=0;pc_display_menu_mouse_footer(footer_draw);
}
static unsigned profile_draws;
static uint32_t profile_colors[4];
static float profile_x[4],profile_y[4];
static char profile_labels[4][100];
static void profile_draw(void)
{
    CHECK(profile_draws<4);
    CHECK(menu_mouse_profile_icons);
    profile_colors[profile_draws]=WORD_AT(g_esp+16);
    profile_x[profile_draws]=FLOAT_AT(g_esp+4);
    profile_y[profile_draws]=FLOAT_AT(g_esp+8);
    snprintf(profile_labels[profile_draws],100,"%s",(char *)&WORD_AT(WORD_AT(g_esp+12)));
    ++profile_draws;g_esp+=4;
}
static void audio_draw_original(void) {g_esp+=4;}
static void audio_tracks(uint32_t m,uint32_t music,uint32_t sound,int compact)
{
    for(unsigned i=0;i<2;i++) {
        uint32_t row=i?sound:music;
        WORD_AT(row)=4;WORD_AT(row+0x88)=m;WORD_AT(row+0x14)=i?3:1;
        FLOAT_AT(0x7000)=180;FLOAT_AT(0x7004)=100.f+(float)i*100;
        FLOAT_AT(0x7008)=460;FLOAT_AT(0x700c)=160.f+(float)i*100;
        g_esp=0x1800;WORD_AT(g_esp+4)=m;WORD_AT(g_esp+8)=row;WORD_AT(g_esp+12)=0x7000;
        pc_display_menu_audio_draw(audio_draw_original,compact);CHECK(g_esp==0x1804);
    }
}
static void audio_tests(void)
{
    const uint32_t m=0x2000,music=0x3000,sound=0x3400;
    memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
    memset(menu_mouse_footer,0,sizeof menu_mouse_footer);menu_slider_drag=0;
    MenuSliderTrack mix_track={0};mix_track.x=100.f;mix_track.w=100.f;
    for(unsigned i=0;i<6;i++) {
        menu_slider_set(&mix_track,MENU_AUDIO_MIX+i,125.f);
        CHECK(slider_mix_index==i && slider_mix_value==25);
    }
    CHECK(pc_music_slider_extra_set(0));
    active=1;navigation=0;WORD_AT(0x79094c)=101;
    WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(m+0x1b0)=3;WORD_AT(m+0x178)=music;WORD_AT(music+4)=sound;
    FLOAT_AT(m+0xe4)=100;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=540;FLOAT_AT(m+0xf0)=400;
    WORD_AT(0x7ba16c)=1;WORD_AT(0x7ba178)=0x6000;WORD_AT(0x6008)=42;
    for(unsigned layout=0;layout<2;layout++) for(unsigned ratio=0;ratio<4;ratio++) {
        const unsigned widths[]={640,1920,3440,1280},heights[]={480,1080,1440,1024};
        shape_w=widths[ratio];shape_h=heights[ratio];
        float scale=fminf((float)shape_w/640,(float)shape_h/480);
        float ox=((float)shape_w-640*scale)*.5f,oy=((float)shape_h-480*scale)*.5f;
        cursor=(PcMenuPointer){0,0,(float)shape_w,(float)shape_h,1,0,0,0};run(m);
        audio_tracks(m,music,sound,(int)layout);
        MenuSliderTrack *t=&menu_slider_tracks[0];
        CHECK(t->x==225 && t->w==215 && t->h==(layout?10:20));
        WORD_AT(0x5236bc)=16;WORD_AT(0x5236c0)=16;
        /* Music: 24 positions over the same bar; the word keeps 0..16 */
        cursor.x=ox+(t->x+t->w*.25f)*scale;cursor.y=oy+(t->y+2)*scale;
        run(m);cursor.left=1;run(m);
        CHECK(WORD_AT(0x5236bc)==6 && pc_music_slider_extra()==0 && WORD_AT(m+0x198)==music);
        CHECK(!(WORD_AT(m+0xc4)&0x10) && menu_slider_drag==music);
        unsigned previews=music_previews;run(m);CHECK(music_previews==previews);
        cursor.x=ox+(t->x+t->w*.75f)*scale;cursor.y=oy+(t->y+105)*scale;cursor.wheel=-1;
        run(m);CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==2 && WORD_AT(0x5236c0)==16);
        CHECK(WORD_AT(m+0x198)==music && !(WORD_AT(m+0xc4)&0x001F001F));
        cursor.x=ox+(t->x-30)*scale;run(m);CHECK(WORD_AT(0x5236bc)==0 && pc_music_slider_extra()==0);
        cursor.x=ox+(t->x+t->w+30)*scale;run(m);
        CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==PC_MUSIC_SLIDER_EXTRA_MAX);
        cursor.left=0;run(m);CHECK(!menu_slider_drag);
        t=&menu_slider_tracks[1];cursor.x=ox+(t->x+t->w*.5f)*scale;cursor.y=oy+(t->y+2)*scale;
        run(m);cursor.left=1;run(m);CHECK(WORD_AT(0x5236c0)==8);
        CHECK(WORD_AT(m+0x198)==sound && WORD_AT(0x5236bc)==16);
        cursor.valid=0;run(m);cursor.valid=1;cursor.x+=20;run(m);
        CHECK(!menu_slider_drag && WORD_AT(0x5236c0)==8); /* focus loss cancels */
        cursor.left=0;run(m);WORD_AT(sound+0x28)=1;cursor.left=1;run(m);
        CHECK(!menu_slider_drag && WORD_AT(0x5236c0)==8); /* disabled */
        WORD_AT(sound+0x28)=0;cursor.left=0;run(m);tick+=101;cursor.left=1;run(m);
        CHECK(!menu_slider_drag && WORD_AT(0x5236c0)==8); /* stale draw */
        audio_tracks(m,music,sound,(int)layout);run(m);
        CHECK(!menu_slider_drag); /* held button cannot resume after cancellation */
        cursor.left=0;run(m);cursor.left=1;run(m);CHECK(menu_slider_drag==sound);
        ++shape_w;run(m);CHECK(!menu_slider_drag); /* resize invalidates drag */
        --shape_w;cursor.left=0;run(m);cursor.left=1;run(m);
        WORD_AT(m+4)=1;run(m);CHECK(!menu_slider_drag); /* replaced menu */
        WORD_AT(m+4)=0;cursor.left=0;run(m);
    }
    WORD_AT(m+0x18c)=3;
    menu_controller_speed_tick(m,sub_00074760);
    CHECK(music_previews && sound_previews);
    CHECK(pc_menu_slider_value(-1,0,100,16)==0 && pc_menu_slider_value(101,0,100,16)==16);
    CHECK(pc_menu_slider_value(NAN,0,100,16)==0 && pc_menu_slider_value(1,0,0,16)==0);
}
/* The audio painter's call to the bar primitive sub_000814B0: fraction =
 * word x 1/16 at [esp+4], from 0x002C35F4 (return 0x002C35F9) or the compact
 * 0x002C3704 (0x002C3709). */
static uint32_t bar_return=0x002C35F9u;
static float bar_fraction;
static void audio_bar_painter(void)
{
    uint32_t frame=g_esp;
    g_esp=0x1900;WORD_AT(g_esp)=bar_return;
    FLOAT_AT(g_esp+4)=(float)WORD_AT(0x5236bc)*.0625f;
    WORD_AT(g_esp+8)=225;WORD_AT(g_esp+12)=130;WORD_AT(g_esp+16)=215;WORD_AT(g_esp+20)=20;
    pc_display_menu_slider_bar(audio_draw_original);CHECK(g_esp==0x1904);
    bar_fraction=FLOAT_AT(0x1904);
    g_esp=frame+4;
}
static float audio_bar(uint32_t m,uint32_t row,uint32_t id,int compact)
{
    WORD_AT(row)=4;WORD_AT(row+0x88)=m;WORD_AT(row+0x14)=id;
    FLOAT_AT(0x7000)=180;FLOAT_AT(0x7004)=100;FLOAT_AT(0x7008)=460;FLOAT_AT(0x700c)=160;
    g_esp=0x1800;WORD_AT(g_esp+4)=m;WORD_AT(g_esp+8)=row;WORD_AT(g_esp+12)=0x7000;
    bar_fraction=-1;
    pc_display_menu_audio_draw(audio_bar_painter,compact);CHECK(g_esp==0x1804);
    return bar_fraction;
}
/* Stock sub_002C3720 for the focused item: Left (0x40000) first, then Right
 * (0x80000), clamped 0..16; a change calls sub_00045C60 and the click. */
static void audio_tick_original(void)
{
    uint32_t menu=WORD_AT(g_esp+4),c4=WORD_AT(menu+0xc4),v=WORD_AT(0x5236bc),old=v;
    if(audio_menu_active && WORD_AT(audio_focus+0x14)==1 && !(WORD_AT(audio_focus+0x28)&1u)) {
        if(c4&0x40000u) v=(int32_t)v-1<=0?0:v-1;
        else if(c4&0x80000u) v=v+1>=16?16:v+1;
        WORD_AT(0x5236bc)=v;
        if(v!=old) {++music_previews;++sound_previews;}
    }
    g_esp+=4;
}
static void audio_key(uint32_t m,uint32_t keys)
{
    WORD_AT(m+0xc4)=keys;g_esp=0x1800;WORD_AT(g_esp+4)=m;
    pc_display_menu_audio_tick(audio_tick_original);CHECK(g_esp==0x1804);
    WORD_AT(m+0xc4)=0;
    CHECK(WORD_AT(0x5236bc)<=16);                    /* the profile's word never past 16 */
}
static void music_ini(char *out,size_t bytes)
{
    const char *display=getenv("TSFP_DISPLAY_CONFIG");
    CHECK(display && strlen(display)+16<bytes);
    snprintf(out,bytes,"%s",display);
    char *slash=strrchr(out,'/'),*back=strrchr(out,'\\');
    if(back>slash) slash=back;
    snprintf(slash?slash+1:out,bytes-(size_t)(slash?slash+1-out:0),"pc-music.ini");
}
static void music_slider_tests(void)
{
    const uint32_t m=0x2000,music=0x3000,sound=0x3400;
    const uint32_t left=0x40000u,right=0x80000u;
    char path[600],text[256]={0};
    FILE *f;
    memset(memory,0,sizeof memory);
    WORD_AT(0x7ba16c)=1;WORD_AT(0x7ba178)=0x6000;WORD_AT(0x6008)=42;
    WORD_AT(music+0x14)=1;WORD_AT(sound+0x14)=3;audio_focus=music;audio_menu_active=1;
    music_ini(path,sizeof path);
    f=fopen(path,"wb");CHECK(f);if(f) {fputs("TSFP_MUSIC_V1\narcade=x.wav\ngain_db=-3\n",f);fclose(f);}
    pc_music_extra_live=-1;CHECK(pc_music_slider_extra()==0);
    /* bar: position / 24 in both layouts; other bars and callers untouched */
    for(unsigned position=0;position<=MENU_MUSIC_TICKS;position++) {
        WORD_AT(0x5236bc)=position<16?position:16;
        pc_music_extra_live=position>16?(int)position-16:0;
        float want=(float)position/24.f;
        CHECK(audio_bar(m,music,1,0)==want && audio_bar(m,music,1,1)==want && want<=1.f);
        bar_return=0x002C3709u;CHECK(audio_bar(m,music,1,1)==want);bar_return=0x002C35F9u;
    }
    WORD_AT(0x5236bc)=8;pc_music_extra_live=0;
    CHECK(audio_bar(m,sound,3,0)==.5f);                /* the Sound bar keeps 16 steps */
    bar_return=0x002EA3E0u;CHECK(audio_bar(m,music,1,0)==.5f);bar_return=0x002C35F9u;
    audio_bar_painter();CHECK(bar_fraction==.5f);      /* outside an audio row */
    WORD_AT(0x5236bc)=11;CHECK(audio_bar(m,music,1,0)==11.f/24.f);
    /* keys: 0..16 exactly as stock, then Right adds ticks up to 8 */
    WORD_AT(0x5236bc)=15;pc_music_slider_extra_set(0);
    unsigned clicks=sound_previews,previews=music_previews;
    audio_key(m,right);CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==0);
    CHECK(sound_previews==clicks+1 && music_previews==previews+1);
    audio_key(m,right);CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==1);
    CHECK(sound_previews==clicks+2 && music_previews==previews+1);   /* click only: stock volume unchanged */
    for(int i=0;i<10;i++) audio_key(m,right);
    CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==8 && sound_previews==clicks+9);
    f=fopen(path,"rb");CHECK(f);if(f) {CHECK(fread(text,1,sizeof text-1,f)>0);fclose(f);}
    CHECK(!strcmp(text,"TSFP_MUSIC_V1\narcade=x.wav\ngain_db=-3.00\nslider_extra=8\n"));
    pc_music_extra_live=-1;CHECK(pc_music_slider_extra()==8);  /* read back */
    audio_key(m,left|right);                           /* Left first, as stock */
    CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==7 && music_previews==previews+3);
    for(int i=0;i<7;i++) audio_key(m,left);
    CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==0);
    audio_key(m,left);CHECK(WORD_AT(0x5236bc)==15 && pc_music_slider_extra()==0);
    /* only the focused, enabled Music item of an active menu */
    WORD_AT(0x5236bc)=16;pc_music_slider_extra_set(3);
    WORD_AT(music+0x28)=1;audio_key(m,right);audio_key(m,left);
    CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==3);
    WORD_AT(music+0x28)=0;audio_focus=sound;audio_key(m,right);CHECK(pc_music_slider_extra()==3);
    audio_focus=music;audio_menu_active=0;audio_key(m,right);CHECK(pc_music_slider_extra()==3);
    audio_menu_active=1;audio_key(m,0);CHECK(pc_music_slider_extra()==3);
    /* a profile below 16 ignores the stored ticks; reaching 16 again starts at 16 */
    WORD_AT(0x5236bc)=11;CHECK(menu_music_position()==11 && audio_bar(m,music,1,0)==11.f/24.f);
    for(int i=0;i<5;i++) audio_key(m,right);
    CHECK(WORD_AT(0x5236bc)==16 && pc_music_slider_extra()==0 && menu_music_position()==16);
    pc_music_slider_extra_set(99);CHECK(pc_music_slider_extra()==PC_MUSIC_SLIDER_EXTRA_MAX);
    pc_music_slider_extra_set(-4);CHECK(pc_music_slider_extra()==0);
    remove(path);
}
/* Simulate the original sensitivity painter calling its shared bar primitive.
 * The uneven width represents translated labels; the adapter must use exactly
 * these draw arguments rather than assume the FOV/audio bar's dimensions. */
static float speed_painted;
static void speed_bar_original(void) {speed_painted=FLOAT_AT(g_esp+4);g_esp+=4;}
static void sensitivity_painter(void)
{
    uint32_t frame=g_esp;
    g_esp=0x1900;WORD_AT(g_esp)=0x002EA3E0;
    WORD_AT(g_esp+8)=287;WORD_AT(g_esp+12)=157;
    WORD_AT(g_esp+16)=137;WORD_AT(g_esp+20)=13;
    FLOAT_AT(g_esp+4)=FLOAT_AT(0x7ba3dc+WORD_AT(0x7ba9e0)*0x1e0);
    float saved=FLOAT_AT(g_esp+4);
    pc_display_menu_slider_bar(speed_bar_original);CHECK(g_esp==0x1904);
    CHECK(fabsf(speed_painted-((menu_slider_draw_menu && WORD_AT(0x7ba9e0)<4)?saved/1.5f:saved))<.00001f && FLOAT_AT(0x1904)==saved);
    g_esp=frame+4;
}
static void setting_tracks(uint32_t m,uint32_t sensitivity,uint32_t fov)
{
    WORD_AT(sensitivity)=4;WORD_AT(sensitivity+0x88)=m;WORD_AT(sensitivity+0x14)=9;
    WORD_AT(fov)=4;WORD_AT(fov+0x88)=m;WORD_AT(fov+0x14)=2;
    g_esp=0x1800;WORD_AT(g_esp+4)=m;WORD_AT(g_esp+8)=sensitivity;
    pc_display_menu_sensitivity_draw(sensitivity_painter);CHECK(g_esp==0x1804);
    CHECK(!menu_slider_draw_menu && !menu_slider_draw_item);
    menu_slider_capture(MENU_FOV,m,fov,310,210,100,8);
}
static void setting_slider_tests(void)
{
    const uint32_t m=0x2000,sensitivity=0x3000,fov=0x3400;
    const unsigned widths[]={640,1920,3440,1280},heights[]={480,1080,1440,1024};
    for(unsigned pause=0;pause<2;pause++) for(unsigned ratio=0;ratio<4;ratio++)
    for(unsigned player=0;player<4;player++) {
        memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
        memset(menu_mouse_footer,0,sizeof menu_mouse_footer);
        memset(menu_slider_tracks,0,sizeof menu_slider_tracks);menu_slider_drag=0;
        active=1;navigation=0;WORD_AT(0x79094c)=pause?1:101;
        WORD_AT(0x761c48)=0x7000;WORD_AT(0x7000)=pause==1;
        WORD_AT(0x7ba9e0)=player;WORD_AT(0x7ba16c)=1;WORD_AT(0x7ba178)=0x6000;
        WORD_AT(0x6008)=42;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
        WORD_AT(m+0x1b0)=3;WORD_AT(m+0x178)=sensitivity;WORD_AT(sensitivity+4)=fov;
        FLOAT_AT(m+0xe4)=100;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=540;FLOAT_AT(m+0xf0)=400;
        shape_w=widths[ratio];shape_h=heights[ratio];
        float scale=fminf((float)shape_w/640,(float)shape_h/480);
        float ox=((float)shape_w-640*scale)*.5f,oy=((float)shape_h-480*scale)*.5f;
        cursor=(PcMenuPointer){0,0,(float)shape_w,(float)shape_h,1,0,0,0};run(m);
        setting_tracks(m,sensitivity,fov);
        MenuSliderTrack *t=&menu_slider_tracks[MENU_SENSITIVITY];
        CHECK(t->x==287 && t->y==157 && t->w==137 && t->h==13);
        uint32_t value_address=0x7ba3dc+player*0x1e0;
        FLOAT_AT(value_address)=1;
        cursor.x=ox+(t->x+t->w*.25f)*scale;cursor.y=oy+(t->y+2)*scale;
        run(m);CHECK(FLOAT_AT(value_address)==1); /* hover never adjusts */
        cursor.left=1;run(m);CHECK(FLOAT_AT(value_address)==.4f);
        CHECK(WORD_AT(m+0x198)==sensitivity && !(WORD_AT(m+0xc4)&0x10));
        unsigned previews=sensitivity_previews;run(m);CHECK(previews==sensitivity_previews);
        cursor.x=ox+(t->x+t->w*.75f)*scale;cursor.y=oy+212*scale;cursor.wheel=1;
        run(m);CHECK(fabsf(FLOAT_AT(value_address)-1.15f)<.00001f && !menu_mouse.wheel_pending);
        CHECK(WORD_AT(m+0x198)==sensitivity); /* passing FOV cannot retarget */
        cursor.x=ox+(t->x-10)*scale;run(m);CHECK(FLOAT_AT(value_address)==0);
        cursor.x=ox+(t->x+t->w+10)*scale;run(m);CHECK(FLOAT_AT(value_address)==1.5f);
        for(unsigned other=0;other<4;other++) if(other!=player)
            CHECK(FLOAT_AT(0x7ba3dc+other*0x1e0)==0); /* selected player only */
        /* Reusing the same menu/row for another player must cancel a hold,
         * even if that player's painter already refreshed the cache. */
        WORD_AT(0x7ba9e0)=(player+1)%4;setting_tracks(m,sensitivity,fov);run(m);
        CHECK(!menu_slider_drag && FLOAT_AT(0x7ba3dc+((player+1)%4)*0x1e0)==0);
        WORD_AT(0x7ba9e0)=player;setting_tracks(m,sensitivity,fov);
        cursor.left=0;run(m);cursor.x=ox+335*scale;cursor.y=oy+213*scale;
        run(m);unsigned clicks=video_click_sounds;
        cursor.left=1;run(m);CHECK(slider_fov==55 && menu_slider_drag==fov && video_click_sounds==clicks+1);
        cursor.x=ox+410*scale;run(m);CHECK(slider_fov==100 && video_click_sounds==clicks+1);
        cursor.x=ox+300*scale;run(m);CHECK(slider_fov==40);
        cursor.valid=0;run(m);cursor.valid=1;cursor.x=ox+360*scale;run(m);
        CHECK(slider_fov==40 && !menu_slider_drag); /* focus loss */
        cursor.left=0;run(m);cursor.left=1;run(m);CHECK(slider_fov==70);
        ++shape_w;setting_tracks(m,sensitivity,fov);run(m);CHECK(!menu_slider_drag);
        --shape_w;cursor.left=0;run(m);setting_tracks(m,sensitivity,fov);
        WORD_AT(fov+0x28)=1;cursor.left=1;run(m);CHECK(!menu_slider_drag);
        WORD_AT(fov+0x28)=0;cursor.left=0;run(m);tick+=101;cursor.left=1;run(m);
        CHECK(!menu_slider_drag); /* stale geometry */
        setting_tracks(m,sensitivity,fov);cursor.left=0;run(m);cursor.left=1;run(m);
        CHECK(menu_slider_drag==fov);active=0;run(m);CHECK(!menu_slider_drag);
    }
    CHECK(sensitivity_previews);
    /* A standalone capacity/progress meter cannot register a hit target. */
    memset(menu_slider_tracks,0,sizeof menu_slider_tracks);
    sensitivity_painter();CHECK(!menu_slider_tracks[MENU_SENSITIVITY].item);
    WORD_AT(0x7ba9e0)=4;setting_tracks(m,sensitivity,fov);
    CHECK(!menu_slider_tracks[MENU_SENSITIVITY].item); /* invalid player */
    memset(memory,0,sizeof memory);WORD_AT(sensitivity+0x88)=m;WORD_AT(sensitivity+0x14)=9;
    FLOAT_AT(0x7004)=100.f;FLOAT_AT(0x700c)=160.f;centered_controls=1;
    g_esp=0x1800;WORD_AT(g_esp+4)=m;WORD_AT(g_esp+8)=sensitivity;WORD_AT(g_esp+12)=0x7000;
    pc_display_menu_sensitivity_draw(sensitivity_painter);
    CHECK(menu_slider_tracks[MENU_SENSITIVITY].y==123.f && menu_slider_tracks[MENU_SENSITIVITY].w==137.f);
    CHECK(WORD_AT(0x190c)==157 && !menu_slider_draw_bounds_valid && !menu_slider_draw_menu);
    centered_controls=0;

}
/* Feed the production wrappers the final native arrow draw rectangles. */
static void choice_capture(uint32_t item,unsigned direction,float x)
{
    g_esi=item;g_esp=0x1900;
    WORD_AT(g_esp)=direction==4?0x7ba56:0x7ba30;
    FLOAT_AT(g_esp+4)=x;FLOAT_AT(g_esp+8)=110;
    FLOAT_AT(g_esp+12)=x+7;FLOAT_AT(g_esp+16)=122;
    pc_display_menu_choice_arrow(audio_draw_original,direction);
    CHECK(g_esp==0x1904 && g_esi==item);
}
/* Custom painters reuse ESI; their owning row must come from the scoped
   painter arguments, and decorative triangles outside that scope stay inert. */
static unsigned custom_painter;
static void custom_choice_painter(void)
{
    const uint32_t callers[2][2]={{0x19f174,0x19f1d8},{0x360edd,0x360f74}};
    uint32_t frame=g_esp;
    for(unsigned i=0;i<2;i++) {
        g_esi=0xdeadbeef;g_esp=0x1900;WORD_AT(g_esp)=callers[custom_painter][i];
        FLOAT_AT(g_esp+4)=i?340:220;FLOAT_AT(g_esp+8)=110;
        FLOAT_AT(g_esp+12)=FLOAT_AT(g_esp+4)+7;FLOAT_AT(g_esp+16)=122;
        pc_display_menu_choice_arrow(audio_draw_original,i?8:4);
    }
    g_esp=frame+4;
}
static float spinner_rect[4];
static void spinner_arrow_draw(void)
{for(unsigned i=0;i<4;i++)spinner_rect[i]=FLOAT_AT(g_esp+4+i*4);g_esp+=4;}
static void mapmaker_spinner_tests(void)
{
    const unsigned item=0x3000,menu=0x2000;
    WORD_AT(item+0x88)=menu;g_esi=item;
    for(unsigned scenario=0;scenario<4;scenario++)for(unsigned direction=0;direction<2;direction++) {
        WORD_AT(0x79094c)=scenario==1?100:102;WORD_AT(item+0xb4)=scenario==2?1:6;
        g_esp=0x1800;WORD_AT(g_esp)=scenario==3?0x1234:direction?0x72728:0x72706;
        FLOAT_AT(g_esp+4)=100;FLOAT_AT(g_esp+8)=100;
        FLOAT_AT(g_esp+12)=164;FLOAT_AT(g_esp+16)=112;
        pc_display_menu_choice_arrow(spinner_arrow_draw,direction?8:4);
        CHECK(g_esp==0x1804 && FLOAT_AT(0x1804)==100 && FLOAT_AT(0x180c)==164);
        CHECK(spinner_rect[0]==(scenario?100.f:126.f));
        CHECK(spinner_rect[2]==(scenario?164.f:138.f));
        CHECK(spinner_rect[1]==100 && spinner_rect[3]==112);
    }
    /* Numeric arrows dispatch native Previous/Next, never text-edit Confirm.
     * Reused rows, stale values and changes of scene must reject old targets. */
    memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
    memset(menu_choice_arrows,0,sizeof menu_choice_arrows);
    active=1;navigation=0;shape_w=640;shape_h=480;
    WORD_AT(0x79094c)=102;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(menu+4)=0x52e100;WORD_AT(menu+0x1b0)=3;WORD_AT(menu+0x178)=item;
    WORD_AT(item)=4;WORD_AT(item+0x88)=menu;WORD_AT(item+0x14)=7;
    WORD_AT(item+0xb4)=6;WORD_AT(item+0x48)=0x4000;WORD_AT(0x4000)=1;
    FLOAT_AT(menu+0xe4)=80;FLOAT_AT(menu+0xe8)=70;FLOAT_AT(menu+0xec)=570;FLOAT_AT(menu+0xf0)=400;
    FLOAT_AT(item+0x78)=100;FLOAT_AT(item+0x7c)=100;
    FLOAT_AT(item+0x80)=550;FLOAT_AT(item+0x84)=132;
    for(unsigned direction=0;direction<2;direction++) {
        g_esi=item;g_esp=0x1800;WORD_AT(g_esp)=direction?0x72728:0x72706;
        FLOAT_AT(g_esp+4)=100+200.f*direction;FLOAT_AT(g_esp+8)=100;
        FLOAT_AT(g_esp+12)=164+200.f*direction;FLOAT_AT(g_esp+16)=112;
        pc_display_menu_choice_arrow(spinner_arrow_draw,direction?8:4);
        cursor=(PcMenuPointer){132+200.f*direction,106,640,480,1,0,0,0};
        run(menu);cursor.left=1;run(menu);
        CHECK(WORD_AT(menu+0x198)==item);
        CHECK(WORD_AT(menu+0xc4)==(direction?0x80000u:0x40000u));
        run(menu);CHECK(!WORD_AT(menu+0xc4)); /* one edge while held */
    }
    {
        uint32_t hit=0;
        CHECK(menu_choice_hit(menu,332,106,640,480,&hit)==8 && hit==item);
        WORD_AT(0x4000)=2;CHECK(!menu_choice_hit(menu,332,106,640,480,&hit));
        WORD_AT(0x4000)=1;WORD_AT(item+0x48)=0x4004;
        CHECK(!menu_choice_hit(menu,332,106,640,480,&hit));
        WORD_AT(item+0x48)=0x4000;WORD_AT(0x79094c)=100;
        CHECK(!menu_choice_hit(menu,332,106,640,480,&hit));
        WORD_AT(0x79094c)=102;WORD_AT(item+0x28)=1;
        CHECK(!menu_choice_hit(menu,332,106,640,480,&hit));
        WORD_AT(item+0x28)=0;tick+=101;
        CHECK(!menu_choice_hit(menu,332,106,640,480,&hit));
    }
}
static void choice_tests(void)
{
    const uint32_t m=0x2000,item=0x3000;
    const unsigned widths[]={640,1920,3440,1280},heights[]={480,1080,1440,1024};
    for(unsigned pause=0;pause<2;pause++) for(unsigned ratio=0;ratio<4;ratio++)
    for(unsigned align=0;align<3;align++) {
        memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
        memset(menu_choice_arrows,0,sizeof menu_choice_arrows);
        memset(menu_mouse_footer,0,sizeof menu_mouse_footer);
        memset(menu_slider_tracks,0,sizeof menu_slider_tracks);menu_slider_drag=0;
        active=1;navigation=0;WORD_AT(0x79094c)=pause?1:101;
        WORD_AT(0x761c48)=0x7000;WORD_AT(0x7000)=pause==1;
        WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
        WORD_AT(m+4)=0x9000;WORD_AT(m+0x1b0)=3;WORD_AT(m+0x178)=item;
        WORD_AT(item)=4;WORD_AT(item+0x88)=m;WORD_AT(item+0x14)=7;
        WORD_AT(item+0xb4)=1;WORD_AT(item+0xc8)=2;
        FLOAT_AT(m+0xe4)=80;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=570;FLOAT_AT(m+0xf0)=400;
        FLOAT_AT(item+0x78)=100;FLOAT_AT(item+0x7c)=100;
        FLOAT_AT(item+0x80)=550;FLOAT_AT(item+0x84)=132;
        shape_w=widths[ratio];shape_h=heights[ratio];
        float scale=fminf((float)shape_w/640,(float)shape_h/480);
        float ox=((float)shape_w-640*scale)*.5f,oy=((float)shape_h-480*scale)*.5f;
        float left=120.f+100*align,right=left+120.f;
        choice_capture(item,4,left);choice_capture(item,8,right);
        cursor=(PcMenuPointer){ox+(left+3)*scale,oy+116*scale,(float)shape_w,(float)shape_h,1,0,0,0};
        unsigned clicks=video_click_sounds;
        run(m);cursor.left=1;run(m);
        CHECK(WORD_AT(m+0x198)==item && WORD_AT(m+0xc4)==0x40000);
        CHECK(video_click_sounds==clicks); /* native arrow path already owns its sound */
        CHECK(!(WORD_AT(m+0xc8)&0x1f));
        run(m);CHECK(!WORD_AT(m+0xc4)); /* no repeating while held */
        cursor.left=0;run(m);cursor.x=ox+(right+3)*scale;cursor.left=1;run(m);
        CHECK(WORD_AT(m+0xc4)==0x80000);
        CHECK(video_click_sounds==clicks);
        cursor.left=0;run(m);cursor.x=ox+110*scale;run(m);
        CHECK(video_click_sounds==clicks); /* hovering is silent */
        cursor.left=1;run(m);CHECK(video_click_sounds==clicks+1);
        run(m);CHECK(video_click_sounds==clicks+1); /* held click never repeats */
        for(custom_painter=0;custom_painter<2;custom_painter++) {
            memset(menu_choice_arrows,0,sizeof menu_choice_arrows);
            custom_choice_painter();CHECK(!menu_choice_arrows[0].item);
            g_esp=0x1800;WORD_AT(g_esp+4)=m;WORD_AT(g_esp+8)=item;
            pc_display_menu_choice_draw(custom_choice_painter);
            CHECK(g_esp==0x1804 && !menu_choice_drawing);
            for(unsigned d=0;d<2;d++) {
                cursor.left=0;run(m);cursor.x=ox+(d?343:223)*scale;
                cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)==(d?0x80000u:0x40000u));
            }
        }
        choice_capture(item,4,left);choice_capture(item,8,right);
        cursor.x=ox+(right+3)*scale;
        /* A value change moves the left arrow; old positions cannot change it. */
        cursor.left=0;run(m);WORD_AT(item+0xc8)=3;cursor.left=1;run(m);
        CHECK(WORD_AT(m+0xc4)!=0x80000);
        choice_capture(item,4,left-20);choice_capture(item,8,right);
        cursor.left=0;run(m);cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)==0x80000);
        cursor.left=0;run(m);WORD_AT(item+0x28)=1;cursor.left=1;run(m);CHECK(!WORD_AT(m+0xc4));
        WORD_AT(item+0x28)=0;cursor.left=0;run(m);tick+=101;cursor.left=1;run(m);
        CHECK(WORD_AT(m+0xc4)!=0x80000); /* stale draw */
        choice_capture(item,8,right);cursor.left=0;run(m);FLOAT_AT(m+0xec)=right;
        cursor.left=1;run(m);CHECK(!WORD_AT(m+0xc4)); /* clipped */
        FLOAT_AT(m+0xec)=570;cursor.left=0;run(m);FLOAT_AT(item+0x7c)+=1;
        cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)!=0x80000); /* scrolled row */
        FLOAT_AT(item+0x7c)-=1;choice_capture(item,8,right);
        cursor.left=0;run(m);++shape_w;cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)!=0x80000);
        --shape_w;cursor.left=0;run(m);cursor.valid=0;cursor.left=1;run(m);
        cursor.valid=1;run(m);CHECK(!WORD_AT(m+0xc4)); /* held across focus loss */
        cursor.left=0;run(m);cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)==0x80000);
        cursor.left=0;run(m);WORD_AT(item+0xb8)=0x400000;cursor.left=1;run(m);
        CHECK(WORD_AT(m+0xc4)!=0x80000); /* deliberately hidden arrows */
        WORD_AT(item+0xb8)=0;cursor.left=0;run(m);WORD_AT(m+4)=0x9004;
        cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)!=0x80000); /* descriptor reused */
    }
}
static uint32_t team_seen;
static void team_tick_original(void)
{
    team_seen=WORD_AT(WORD_AT(0x76b0fc)?0x6b94d8:0x6b93e0);
    g_esp+=4;
}
static void team_draw_original(void)
{
    uint32_t frame=g_esp;
    for(unsigned i=0;i<2;i++) {
        g_esp=0x1900;WORD_AT(g_esp)=i?0x2e4f48:0x2e4efb;
        FLOAT_AT(g_esp+4)=i?300:100;FLOAT_AT(g_esp+8)=110;
        FLOAT_AT(g_esp+12)=FLOAT_AT(g_esp+4)+7;FLOAT_AT(g_esp+16)=122;
        pc_display_menu_choice_arrow(audio_draw_original,i?8:4);
    }
    g_esp=frame+4;
}
static void team_capture(void)
{
    g_esp=0x1800;WORD_AT(g_esp)=0x2ee804;WORD_AT(g_esp+4)=0x725c;
    pc_display_menu_team_draw(team_draw_original);CHECK(g_esp==0x1804 && !menu_team_drawing);
}
static void team_run(void)
{
    uint32_t a=WORD_AT(0x6b93e0),b=WORD_AT(0x6b94d8);
    g_esp=0x1800;WORD_AT(g_esp+4)=0x3000;
    pc_display_menu_team_tick(team_tick_original);
    CHECK(g_esp==0x1804 && WORD_AT(0x6b93e0)==a && WORD_AT(0x6b94d8)==b);
}
static void team_tests(void)
{
    const unsigned widths[]={640,1920,3440,1280},heights[]={480,1080,1440,1024};
    for(unsigned network=0;network<2;network++) for(unsigned ratio=0;ratio<4;ratio++) {
        memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
        memset(menu_team_arrows,0,sizeof menu_team_arrows);
        measure_profile=0;active=1;footer_enabled=1;
        memset(menu_mouse_footer,0,sizeof menu_mouse_footer);
        WORD_AT(0x79094c)=49;WORD_AT(0x761c48)=0x7000;WORD_AT(0x7000)=0x401;
        WORD_AT(0x76b0fc)=network;WORD_AT(0x761bbc)=0x2000;WORD_AT(0x2170)=0x3000;
        WORD_AT(0x3004)=0x524ad8;WORD_AT(0x31b0)=3;WORD_AT(0x3170)=0x4000;
        WORD_AT(0x4004)=0x524ac8;WORD_AT(0x41b0)=3;
        WORD_AT(0x774028)=0x5000;WORD_AT(0x5020)=1;WORD_AT(0x500c)=0x6000;
        WORD_AT(0x6048)=1;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
        shape_w=widths[ratio];shape_h=heights[ratio];
        float scale=fminf((float)shape_w/640,(float)shape_h/480);
        float ox=((float)shape_w-640*scale)*.5f,oy=((float)shape_h-480*scale)*.5f;
        cursor=(PcMenuPointer){ox+103*scale,oy+116*scale,(float)shape_w,(float)shape_h,1,0,0,0};
        team_capture();team_run();cursor.left=1;team_run();CHECK(team_seen==1);
        team_run();CHECK(!team_seen); /* holding never repeats or confirms */
        cursor.left=0;team_run();cursor.x=ox+303*scale;cursor.left=1;team_run();CHECK(team_seen==2);
        cursor.left=0;team_run();WORD_AT(0x611c)=1;cursor.left=1;team_run();CHECK(!team_seen);
        WORD_AT(0x611c)=0;cursor.left=0;team_run();WORD_AT(0x6048)=2;
        cursor.left=1;team_run();CHECK(!team_seen); /* prior team geometry */
        team_capture();cursor.left=0;team_run();cursor.left=1;team_run();CHECK(team_seen==2);
        cursor.left=0;team_run();tick+=101;cursor.left=1;team_run();CHECK(!team_seen);
        team_capture();cursor.left=0;team_run();++shape_w;cursor.left=1;team_run();CHECK(!team_seen);
        --shape_w;cursor.left=0;team_run();cursor.valid=0;cursor.left=1;team_run();CHECK(!team_seen);
        cursor.valid=1;team_run();CHECK(!team_seen);cursor.left=0;team_run();
        WORD_AT(0x603c)=1;cursor.left=1;team_run();CHECK(!team_seen);WORD_AT(0x603c)=0;
        cursor.left=0;team_run();WORD_AT(0x4170)=0x8000;cursor.left=1;team_run();CHECK(!team_seen);
        WORD_AT(0x4170)=0;cursor.left=0;team_run();
        /* Select/Back are consumed by the parent, before child dispatch. */
        for(unsigned i=0;i<2;i++) {
            WORD_AT(0x4128+i*16)=i;WORD_AT(0x412c+i*16)=0x6500;
            cursor.left=0;team_run();capture_footer(0x4000);
            cursor.x=ox+(90+110*i)*scale;cursor.y=oy+439*scale;cursor.left=1;
            team_run();CHECK(team_seen==(i?0x120u:0x80u));
        }
    }
}
static void character_draw(void)
{
    uint32_t frame=g_esp;
    for(unsigned group=0;group<3;group++) {
        g_esp=0x1800;WORD_AT(g_esp)=0x2c5c32;
        WORD_AT(g_esp+0x5c)=group;WORD_AT(g_esp+36)=0xff7f7f7f;
        FLOAT_AT(g_esp+4)=80;FLOAT_AT(g_esp+8)=60+70.f*group;
        FLOAT_AT(g_esp+12)=140;FLOAT_AT(g_esp+16)=120+70.f*group;
        menu_character_quad();
    }
    /* Native animated variant loop wraps -1 to the last variant. */
    WORD_AT(g_esp)=0x2c5b72;WORD_AT(g_esp+0x5c)=2;WORD_AT(g_esp+0x88)=UINT32_MAX;
    FLOAT_AT(g_esp+4)=150;FLOAT_AT(g_esp+12)=210;
    menu_character_quad();g_esp=frame+4;
}
static void character_capture(uint32_t child)
{g_esp=0x1000;WORD_AT(g_esp+4)=child;pc_display_menu_character_draw(character_draw);CHECK(g_esp==0x1004 && menu_character_count==4); }
static void character_tests(void)
{
    uint32_t parent=0x4000,child=0x5000;
    memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
    active=0; /* This custom child deliberately fails the ordinary row active test. */
    WORD_AT(0x79094c)=101;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(0x7613e4)=0x6000;WORD_AT(0x6000+0x170)=parent;
    WORD_AT(parent+0x16c)=child;WORD_AT(child+0x2c)=parent;
    WORD_AT(parent+4)=0x5237f0;WORD_AT(parent+0x1b0)=3;
    WORD_AT(child+4)=0x5237e0;WORD_AT(child+0x1b0)=3;
    FLOAT_AT(child+0xec)=640;FLOAT_AT(child+0xf0)=414;
    for(unsigned i=0;i<4;i++) WORD_AT(parent+0x128+i*16)=i<2?i:UINT32_MAX;
    WORD_AT(0x75fcf4)=2;WORD_AT(0x78ac98)=3;WORD_AT(0x78ac94)=4;
    WORD_AT(0x78ac9c)=0x00020100;WORD_AT(0x78acdc)=0x00020101;
    for(unsigned i=0;i<4;i++) WORD_AT(0x78a720+i*4)=10+i;
    WORD_AT(0x78abd0)=0x01ffffff;WORD_AT(0x78a140)=10;
    unsigned sizes[][2]={{4,3},{16,9},{21,9},{32,9}};
    for(unsigned a=0;a<4;a++) for(unsigned network=0;network<2;network++) {
        shape_w=sizes[a][0];shape_h=sizes[a][1];WORD_AT(0x76b0fc)=network;
        float width=480.f*shape_w/shape_h;
        cursor=(PcMenuPointer){width*.5f-210,220,width,480,1,0,0,0};
        WORD_AT(0x78a248)=0;WORD_AT(0x78a150)=0;run(parent);character_capture(child);
        g_ecx=123;g_edx=456;g_edi=789;cursor.left=1;run(parent);
        CHECK(WORD_AT(0x78a248)==2 && WORD_AT(0x78a140)==12 && !early_action);
        CHECK(g_ecx==123 && g_edx==456 && g_edi==789);
        unsigned previews=character_previews;run(parent);CHECK(character_previews==previews);
        /* A second click on the previewed portrait confirms it (Select). */
        cursor.left=0;run(parent);character_capture(child);cursor.left=1;run(parent);
        CHECK((early_source&0x80u) && character_previews==previews && WORD_AT(0x78a248)==2);
        run(parent);CHECK(!(early_source&0x80u));
        /* The previewed portrait gives way to the 3D model: a click anywhere
         * off the portraits and footer Back confirms the previewed character. */
        cursor.left=0;run(parent);character_capture(child);cursor.x=width*.5f+150;cursor.left=1;run(parent);
        CHECK(early_source&0x80u);CHECK(!(early_source&0x100u));
        CHECK(character_previews==previews);CHECK(WORD_AT(0x78a248)==2);
        cursor.left=0;cursor.x=width*.5f-210;run(parent);
        cursor.left=0;run(parent);character_capture(child);cursor.x=width*.5f-140;
        cursor.left=1;run(parent);CHECK(WORD_AT(0x78a150)==1 && WORD_AT(0x78a140)==13 && WORD_AT(0x78a144)==1);
        CHECK(!(early_source&0x80u)); /* another portrait previews, never confirms */
        cursor.left=0;run(parent);character_capture(child);cursor.wheel=-1;run(parent);
        CHECK(WORD_AT(0x78a248)==0); /* wheel wraps and never confirms */
        cursor.wheel=1;run(parent);CHECK(WORD_AT(0x78a248)==2 && WORD_AT(0x78a150)==1);
        menu_mouse.wheel_pending=0;cursor.left=0;run(parent);character_capture(child);
        cursor.x=width*.5f-210;tick+=101;cursor.left=1;previews=character_previews;run(parent);
        CHECK(character_previews==previews); /* stale quad */
        cursor.left=0;run(parent);character_capture(child);cursor.valid=0;cursor.left=1;run(parent);
        CHECK(character_previews==previews);cursor.valid=1;run(parent);CHECK(character_previews==previews);
        cursor.left=0;run(parent);character_capture(child);shape_w++;cursor.left=1;run(parent);
        CHECK(character_previews==previews);shape_w--;
        cursor.left=0;run(parent);character_capture(child);WORD_AT(child+0x38)=1;cursor.left=1;run(parent);
        CHECK(character_previews==previews);WORD_AT(child+0x38)=0;
        cursor.left=0;run(parent);character_capture(child);WORD_AT(child+0x170)=0x6000;cursor.left=1;run(parent);
        CHECK(character_previews==previews);WORD_AT(child+0x170)=0;
        cursor.left=0;run(parent);character_capture(child);WORD_AT(0x75fcf4)=3;cursor.left=1;run(parent);
        CHECK(character_previews==previews);WORD_AT(0x75fcf4)=2;
        cursor.left=0;run(parent);character_capture(child);WORD_AT(0x78a720+8)=99;cursor.left=1;run(parent);
        CHECK(character_previews==previews);WORD_AT(0x78a720+8)=12;
        /* The custom container dispatch must keep raw Select/Back alive for
         * nested native player ticks, then restore both input buffers. */
        cursor.left=0;cursor.x=width*.5f-210;cursor.y=438;run(parent);capture_footer(parent);
        cursor.left=1;run(parent);CHECK(early_source&0x80u);
        run(parent);CHECK(!(early_source&0x80u));
        cursor.left=0;cursor.x=width*.5f-100;run(parent);capture_footer(parent);
        cursor.left=1;run(parent);CHECK(early_source&0x120u);
        cursor.left=0;run(parent);cursor.right=1;run(parent);CHECK(early_source&0x120u);
        cursor.right=0;run(parent);

    }
}
/* MapMaker > Load map: ordinary rows, but the browser tick (sub_0032BDD0)
 * reads Confirm before the row hook, so the click must act in the input hook. */
static void map_browser_tests(void)
{
    const uint32_t m=0x2000,files=0x9000;
    uint32_t rows[3]={0x3000,0x3200,0x3400};
    memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
    active=1;shape_w=16;shape_h=9;WORD_AT(0x76b0fc)=0;
    WORD_AT(0x79094c)=101;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(0x7e71c8)=0x4000;WORD_AT(0x4000+4)=640;WORD_AT(0x4000+0x18)=480;
    WORD_AT(m+4)=0x52ea88;WORD_AT(m+0x1b0)=3;WORD_AT(m+0x178)=rows[0];
    FLOAT_AT(m+0xe4)=100;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=540;FLOAT_AT(m+0xf0)=400;
    WORD_AT(0x778d38)=files;WORD_AT(files+8)=3;
    for(unsigned i=0;i<3;i++) {
        uint32_t r=rows[i];
        WORD_AT(r)=7;WORD_AT(r+4)=i<2?rows[i+1]:0;WORD_AT(r+0x14)=i;WORD_AT(r+0x28)=0x20900;
        FLOAT_AT(r+0x78)=200;FLOAT_AT(r+0x7c)=100+40.f*i;FLOAT_AT(r+0x80)=440;FLOAT_AT(r+0x84)=140+40.f*i;
    }
    /* UI y = cursor.y/1.5 at 1280x720; row 1 spans 140..180. */
    cursor=(PcMenuPointer){640,240,1280,720,1,0,0,0};
    run(m);run(m);WORD_AT(m+0x198)=rows[0]; /* keyboard left row 0 highlighted */
    int before=selections;
    cursor.left=1;run(m);
    CHECK(WORD_AT(m+0x198)==rows[1] && selections==before+1);
    CHECK(!early_action && !(early_source&0x80u) && !WORD_AT(m+0xc4)); /* highlight only */
    run(m);CHECK(!early_action && selections==before+1); /* held press does nothing */
    cursor.left=0;run(m);cursor.left=1;run(m);
    CHECK(early_action==0x10 && (early_source&0x80u) && WORD_AT(m+0x198)==rows[1]);
    CHECK(selections==before+1); /* confirm before the tick, no second row click */
    run(m);CHECK(!early_action);
    /* Hover still highlights through the shared row hook, without confirming. */
    cursor.left=0;cursor.y=300;run(m);CHECK(WORD_AT(m+0x198)==rows[2] && !early_action);
    cursor.left=1;run(m);CHECK(early_action==0x10);cursor.left=0;run(m);
    /* Damaged (flag 1) rows, ids past the file count and other scenes are ignored. */
    WORD_AT(rows[2]+0x28)|=1;WORD_AT(m+0x198)=rows[0];before=selections;
    cursor.left=1;run(m);CHECK(!early_action && WORD_AT(m+0x198)==rows[0] && selections==before);
    cursor.left=0;run(m);WORD_AT(rows[2]+0x28)&=~1u;WORD_AT(files+8)=2;
    cursor.left=1;run(m);CHECK(!early_action); /* only the shared (late) row click */
    cursor.left=0;run(m);WORD_AT(files+8)=3;WORD_AT(0x79094c)=102;
    CHECK(!menu_map_browser_row(m,320,200));WORD_AT(0x79094c)=101;
    WORD_AT(m+4)=0x52ea98;CHECK(!menu_map_browser_row(m,320,200));
    WORD_AT(m+4)=0x52ea88;CHECK(menu_map_browser_row(m,320,200)==rows[2]);
    CHECK(!menu_map_browser_row(m,90,200) && !menu_map_browser_row(m,320,50));
    /* Wheel keeps the shared row navigation (the engine scrolls to the row). */
    cursor.wheel=-1;run(m);CHECK(WORD_AT(m+0xc4)==0x20002 && !early_action);
    cursor.wheel=0;menu_mouse.wheel_pending=0;
}

/* Story / Arcade League / Challenge briefings hold only flag-4 display items,
 * so no row is hit: a fresh left click off the footer is the menu Confirm
 * (+0x1BC callback), delivered before the tick like a footer Select. */
static void briefing_setup(uint32_t m,uint32_t descriptor,uint32_t confirm)
{
    const uint32_t text=0x3000,custom=0x3200;
    memset(memory,0,sizeof memory);memset(&menu_mouse,0,sizeof menu_mouse);
    memset(menu_mouse_footer,0,sizeof menu_mouse_footer);
    active=1;shape_w=16;shape_h=9;navigation=0;footer_enabled=1;WORD_AT(0x76b0fc)=0;
    WORD_AT(0x79094c)=101;WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(0x7e71c8)=0x4000;WORD_AT(0x4000+4)=640;WORD_AT(0x4000+0x18)=480;
    WORD_AT(m+4)=descriptor;WORD_AT(m+0x1bc)=confirm;WORD_AT(m+0x1b0)=3;
    WORD_AT(m+0x178)=text;WORD_AT(m+0x198)=0;
    FLOAT_AT(m+0xe4)=100;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=540;FLOAT_AT(m+0xf0)=400;
    WORD_AT(text)=7;WORD_AT(text+4)=custom;WORD_AT(text+0x28)=0x20d04;
    FLOAT_AT(text+0x78)=120;FLOAT_AT(text+0x7c)=100;FLOAT_AT(text+0x80)=520;FLOAT_AT(text+0x84)=300;
    WORD_AT(custom)=8;WORD_AT(custom+0x28)=4;
    FLOAT_AT(custom+0x78)=120;FLOAT_AT(custom+0x7c)=300;FLOAT_AT(custom+0x80)=520;FLOAT_AT(custom+0x84)=380;
    for(unsigned i=0;i<4;i++) {
        WORD_AT(m+0x128+i*16)=i;WORD_AT(m+0x12c+i*16)=0x6000+i;WORD_AT(m+0x130+i*16)=0;
    }
    WORD_AT(0x6000)=0x41;
}
static void briefing_tests(void)
{
    const uint32_t m=0x2000;
    const uint32_t pages[2][2]={{0x5238c0,0x2beaa0},{0x523870,0x2d5f10}};
    for(unsigned page=0;page<2;page++) {
        briefing_setup(m,pages[page][0],pages[page][1]);
        int before=selections;
        /* UI (320,200) is on the text row; (60,40) is empty background. */
        cursor=(PcMenuPointer){640,300,1280,720,1,0,0,0};run(m);run(m);
        cursor.left=1;run(m);
        CHECK(early_action==0x10 && (early_source&0x80u) && (early_held&0x10));
        CHECK(selections==before && !WORD_AT(m+0x198)); /* no row selected */
        run(m);CHECK(!early_action && !(early_source&0x80u)); /* held press */
        cursor.left=0;run(m);cursor.x=640+(60-320)*1.5f;cursor.y=40*1.5f;run(m);
        cursor.left=1;run(m);CHECK(early_action==0x10 && (early_source&0x80u));
        cursor.left=0;run(m);WORD_AT(0x76b0fc)=1;cursor.left=1;run(m);
        CHECK(early_action==0x10 && (early_source&0x80u)); /* network pad block */
        WORD_AT(0x76b0fc)=0;cursor.left=0;run(m);
        /* Footer prompts keep their own actions: Back (slot 1) and the online
         * leaderboard (slot 2) are tested before the briefing click. */
        for(unsigned slot=1;slot<3;slot++) {
            cursor.x=640.f+(90.f+110.f*(float)slot-320.f)*1.5f;cursor.y=438.f*1.5f;
            run(m);capture_footer(m);cursor.left=1;run(m);
            CHECK(early_action==(0x10u<<slot) && !(WORD_AT(m+0xc4)&0x10));
            if(slot==1) CHECK((early_source&0x120u)==0x120u);
            else CHECK((early_source&0x10u) && !(early_source&0x80u));
            cursor.left=0;run(m);
        }
        /* Right-click stays Back through the shared row hook. */
        cursor.x=640;cursor.y=300;cursor.right=1;run(m);
        CHECK(!early_action && (WORD_AT(m+0xc4)&0x20) && !(WORD_AT(m+0xc4)&0x10));
        cursor.right=0;run(m);
        /* The wheel scrolls the text page without confirming. */
        WORD_AT(m+0x40)=8;cursor.wheel=-1;run(m);
        CHECK((early_held&0xf)==2 && !early_action && !(WORD_AT(m+0xc4)&0x10));
        run(m);WORD_AT(m+0x40)=0;menu_mouse.wheel_pending=0;
        /* Other pages and scenes keep the shared rule (flag-4 items: no click). */
        const uint32_t others[][2]={{0x523860,0x2d5f10},{0x5238d0,0x2cad20},
            {pages[page][0],0x2cad20},{pages[!page][0],pages[page][1]}};
        for(unsigned n=0;n<4;n++) {
            WORD_AT(m+4)=others[n][0];WORD_AT(m+0x1bc)=others[n][1];
            cursor.left=0;run(m);cursor.left=1;run(m);
            CHECK(!early_action && !(early_source&0x80u) && !(WORD_AT(m+0xc4)&0x10));
        }
        WORD_AT(m+4)=pages[page][0];WORD_AT(m+0x1bc)=pages[page][1];
        for(int scene=100;scene<=102;scene+=2) {
            WORD_AT(0x79094c)=(uint32_t)scene;CHECK(!menu_briefing_page(m));
        }
        WORD_AT(0x79094c)=101;CHECK(menu_briefing_page(m));
        cursor.left=0;run(m);cursor.left=1;run(m);CHECK(early_action==0x10);
        cursor.left=0;run(m);
    }
}

/* MapMaker lighting list (0x0052DFF0) and its colour sub-lists: their tick
 * reads Back before the row hook, so a right click is Back right after the
 * input read; other editor lists keep the shared row hook's Back. */
static void mapmaker_back_tests(void)
{
    const uint32_t m=0x2000;
    const uint32_t lists[]={0x52dff0,0x52e000,0x52e020,0x52e030,0x52e040,0x52ddfc,0x52de0c,0x52e078};
    for(unsigned n=0;n<8;n++) {
        briefing_setup(m,lists[n],0);WORD_AT(0x79094c)=102;
        cursor=(PcMenuPointer){1200,700,1280,720,1,0,0,0};run(m);run(m); /* outside the list */
        cursor.right=1;run(m);
        if(n<5) CHECK(early_action==0x20 && WORD_AT(m+0xc4)==0x20);
        else CHECK(!early_action && WORD_AT(m+0xc4)==0x20);
        run(m);CHECK(!WORD_AT(m+0xc4)); /* held: once per click */
        cursor.right=0;run(m);
        cursor.x=640;cursor.y=300;cursor.right=1;run(m);  /* inside: the same Back */
        CHECK(WORD_AT(m+0xc4)==0x20 && (n<5)==(early_action==0x20));
        cursor.right=0;run(m);
    }
    WORD_AT(0x79094c)=101;cursor.right=1;run(m);     /* outside MapMaker: shared rule */
    CHECK(!early_action && WORD_AT(m+0xc4)==0x20);
    cursor.right=0;run(m);
}

int main(void)
{
    /* Rendering scopes are exercised by mapmaker_canvas.c; this fixture
     * includes their shared adapter only to validate menu input behavior. */
    (void)mapmaker_canvas_preview_frame;
    (void)mapmaker_canvas_preview_rect;
    (void)mapmaker_canvas_picker_rect;
    const uint32_t m=0x2000,item=0x3000,v=0x4000;
    float x,y;
    CHECK(mapmaker_canvas_placement(0)==0);
    PcMenuPointer p={960,540,1920,1080,1,0,0,0};
    /* The Music slider's ticks past 16 persist in pc-music.ini beside this
     * path: the test must give a disposable one (never config/). */
    CHECK(getenv("TSFP_DISPLAY_CONFIG") && *getenv("TSFP_DISPLAY_CONFIG"));
    CHECK(pc_menu_mouse_position(p,16.f/9,640,480,&x,&y) && x==320 && y==240);
    p.x=480;CHECK(pc_menu_mouse_position(p,16.f/9,640,480,&x,&y) && fabsf(x-106.6667f)<.001f);
    p=(PcMenuPointer){1720,720,3440,1440,1,0,0,0};
    CHECK(pc_menu_mouse_position(p,3440.f/1440,640,480,&x,&y) && x==320 && y==240);
    p.x=100;CHECK(pc_menu_mouse_position(p,3440.f/1440,640,480,&x,&y) && x<0);
    p=(PcMenuPointer){0,500,1920,1080,1,0,0,0};
    CHECK(!pc_menu_mouse_position(p,4.f/3,640,480,&x,&y)); /* pillarbox */
    p=(PcMenuPointer){400,10,800,800,1,0,0,0};
    CHECK(!pc_menu_mouse_position(p,16.f/9,640,480,&x,&y)); /* letterbox */
    p=(PcMenuPointer){540,540,1080,1080,1,0,0,0};
    CHECK(pc_menu_mouse_position(p,1,640,480,&x,&y) && x==320 && y==240);
    p.x=NAN;CHECK(!pc_menu_mouse_position(p,1,640,480,&x,&y));
    /* Render resolution need not equal the window's client size. */
    p=(PcMenuPointer){320,315,640,480,1,0,0,0};
    CHECK(pc_menu_mouse_position(p,16.f/9,640,480,&x,&y) && x==320 && y==340);

    g_xbox_mem_offset=(intptr_t)memory;
    WORD_AT(0x79094c)=101;WORD_AT(0x7e71c8)=v;
    WORD_AT(0x4e8cf0)=640;WORD_AT(0x4e8cf4)=480;
    WORD_AT(v+4)=640;WORD_AT(v+0x18)=480;
    WORD_AT(m+0x1b0)=3;WORD_AT(m+0x178)=item;WORD_AT(item)=4;
    FLOAT_AT(m+0xe4)=100;FLOAT_AT(m+0xe8)=70;FLOAT_AT(m+0xec)=540;FLOAT_AT(m+0xf0)=400;
    FLOAT_AT(item+0x78)=200;FLOAT_AT(item+0x7c)=100;FLOAT_AT(item+0x80)=440;FLOAT_AT(item+0x84)=160;
    /* P1 mouse remains usable while Settings is editing P2. */
    WORD_AT(m+4)=0x523910;WORD_AT(0x5236c4)=2;WORD_AT(0x78ad34)=1;
    cursor=(PcMenuPointer){640,180,1280,720,1,0,0,0};
    run(m);CHECK(!selections && mode);
    cursor.y=181;run(m);CHECK(selections==1 && WORD_AT(m+0x198)==item);
    WORD_AT(m+0x198)=0;run(m);CHECK(!WORD_AT(m+0x198)); /* keyboard keeps selection */
    cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)==0x100010 && selections==2);
    run(m);CHECK(!WORD_AT(m+0xc4)); /* held click does not repeat */
    WORD_AT(m+4)=0;WORD_AT(0x78ad34)=0;
    cursor.left=0;run(m);
    WORD_AT(0x6b93e0)=0x180;cursor.left=1;run(m); /* preserve real pad edges */
    CHECK(WORD_AT(0x6b93e0)==0x180);
    WORD_AT(0x6b93e0)=0;cursor.left=0;run(m);
    WORD_AT(item+0x28)=4;cursor.left=1;run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.left=0;run(m);WORD_AT(item+0x28)=0;
    cursor.x=0;cursor.left=1;run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.left=0;cursor.right=1;run(m);CHECK(WORD_AT(m+0xc4)==0x20);
    run(m);CHECK(!WORD_AT(m+0xc4));
    /* A changed menu cannot consume a button held from the previous one. */
    memcpy((char *)memory+0x5000,(char *)memory+m,0x23c);
    cursor.x=640;cursor.left=1;run(0x5000);CHECK(!WORD_AT(0x5000+0xc4));
    cursor.left=cursor.right=0;run(0x5000);cursor.left=1;run(0x5000);
    CHECK(WORD_AT(0x5000+0xc4)==0x100010);
    cursor.left=0;run(m);cursor.valid=0;cursor.left=1;run(m);
    cursor.valid=1;run(m);CHECK(!WORD_AT(m+0xc4)); /* focus/drag into window */
    cursor.left=0;run(m);active=0;cursor.left=1;run(m);CHECK(!WORD_AT(m+0xc4));
    active=1;cursor.left=0;run(m);
    /* A held controller/key repeat must not move off the item being hovered.
       Once the pointer stops, keyboard/controller navigation owns selection. */
    navigation=0x20002;cursor.x+=2;run(m);CHECK(!WORD_AT(m+0xc4));
    navigation=0x20000;run(m);CHECK(!WORD_AT(m+0xc4)); /* between mouse packets */
    navigation=0x20002;run(m);CHECK(WORD_AT(m+0xc4)==navigation); /* fresh direction */
    /* Clicking into a submenu must retain mouse ownership even if an older
       direction is still held and no further mouse motion arrives. */
    navigation=0x20000;cursor.left=1;run(m);
    CHECK(WORD_AT(m+0xc4)==0x100010);
    run(0x5000);CHECK(!WORD_AT(0x5000+0xc4)); /* no repeat or click-through */
    cursor.left=0;
    for(int n=0;n<30;n++) { run(0x5000);CHECK(!WORD_AT(0x5000+0xc4)); }
    navigation=0x20002;run(0x5000);CHECK(WORD_AT(0x5000+0xc4)==navigation);
    /* Back also claims the pointer, even outside the selectable rows. */
    navigation=0x20000;cursor.x=0;cursor.right=1;run(0x5000);
    CHECK(WORD_AT(0x5000+0xc4)==0x20);
    run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.right=0;run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.valid=0;run(m);CHECK(WORD_AT(m+0xc4)==navigation);
    cursor.valid=1;run(m);CHECK(WORD_AT(m+0xc4)==navigation);
    navigation=0;
    /* Wheel steps navigate without confirming or snapping to the hovered row. */
    cursor.x=640;cursor.wheel=-3;run(m);
    CHECK(WORD_AT(m+0xc4)==0x20002);
    CHECK(!(WORD_AT(m+0xc8)&0x10));
    run(m);CHECK(WORD_AT(m+0xc4)==0x20002);
    run(m);CHECK(WORD_AT(m+0xc4)==0x20002);
    run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.wheel=2;run(m);CHECK(WORD_AT(m+0xc4)==0x10001);
    cursor.wheel=-1;run(m);CHECK(WORD_AT(m+0xc4)==0x20002);
    run(m);CHECK(!WORD_AT(m+0xc4)); /* reversal cancels queued Up */
    cursor.wheel=5;run(m);cursor.valid=0;run(m);
    cursor.valid=1;run(m);CHECK(!WORD_AT(m+0xc4)); /* focus loss drains queue */
    cursor.wheel=5;run(m);run(0x5000);CHECK(!WORD_AT(0x5000+0xc4));
    run(m);cursor.wheel=-5;run(m);navigation=0x10001;run(m);
    CHECK(WORD_AT(m+0xc4)==0x10001);navigation=0;run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.wheel=-5;run(m);cursor.left=1;run(m);
    CHECK(WORD_AT(m+0xc4)==0x100010);cursor.left=0;run(m);CHECK(!WORD_AT(m+0xc4));
    cursor.x+=1;cursor.wheel=-1;int selected_before=selections;run(m);
    CHECK(selections==selected_before && WORD_AT(m+0xc4)==0x20002);
    /* Real wheel notches arrive between frames of continuous pointer motion.
       Hover must not pull the selection back between those notches, or when
       list animation moves a different row underneath the moving cursor. */
    cursor.left=cursor.right=0;cursor.x=640;cursor.y=181;cursor.wheel=0;
    selected_before=selections;WORD_AT(m+0x198)=0;
    for(int frame=0;frame<90;frame++) {
        tick+=16;cursor.y=181.f+(float)(frame%12)*2.f;
        cursor.wheel=(frame<40 && frame%8==0)?-1:0;
        run(m);
        CHECK(selections==selected_before); /* no hover during scroll gesture */
        CHECK(WORD_AT(m+0xc4)==((frame<40 && frame%8==0)?0x20002u:0u));
    }
    tick+=300;run(m);CHECK(selections==selected_before);
    cursor.y+=1;tick+=16;run(m);CHECK(selections==selected_before+1);
    /* A deliberate click remains immediate during the scrolling gesture. */
    cursor.wheel=-1;run(m);cursor.left=1;tick+=16;run(m);
    CHECK(WORD_AT(m+0xc4)==0x100010);cursor.left=0;run(m);
    active=1;WORD_AT(0x79094c)=1;run(m);CHECK(!WORD_AT(m+0xc4));
    /* Pause and quick Objectives accept the same input, but gameplay does not. */
    WORD_AT(0x761c48)=0x7000;WORD_AT(0x7000)=0x101;
    cursor.left=0;cursor.wheel=0;run(m);CHECK(mode);
    cursor.left=1;run(m);CHECK(WORD_AT(m+0xc4)==0x100010);
    /* Paused update still has a cropped world viewport; the menu is drawn
       on the full UI canvas. Its top row must hit the actual visual position. */
    WORD_AT(v+4)=639;WORD_AT(v+0x18)=430;
    cursor.y=154.5f;cursor.left=0;run(m);cursor.left=1;run(m);
    CHECK(WORD_AT(m+0xc4)==0x100010); /* pause pointer matches rendered row */
    WORD_AT(v+4)=640;WORD_AT(v+0x18)=480;
    WORD_AT(0x7000)=1;cursor.left=0;run(m);cursor.right=1;run(m);
    CHECK(WORD_AT(m+0xc4)==0x20);
    WORD_AT(0x761bbc)=0x7500;WORD_AT(0x7500+0x170)=m;WORD_AT(0x761bb8)=UINT32_MAX;
    WORD_AT(0x7000)=0x101;cursor.right=0;run(m);cursor.right=1;run(m);
    CHECK(closed_pause==1 && !(WORD_AT(0x7000)&1) && !mode);
    run(m);CHECK(closed_pause==1); /* held Back cannot toggle it open */
    WORD_AT(0x7000)=0x21;WORD_AT(0x761bb8)=0;cursor.right=0;run(m);cursor.right=1;run(m);
    CHECK(closed_pause==2 && !mode); /* full Pause resumes too */
    WORD_AT(0x7000)=0x21;cursor.right=0;run(m);cursor.right=1;
    g_esp=0x1000;WORD_AT(g_esp+4)=0x7500;
    pc_display_menu_mouse_dispatch(parent_dispatch);
    CHECK(closed_pause==3 && !mode && g_esp==0x1004);
    WORD_AT(0x7000)=0x101;WORD_AT(m+0x1c0)=0x1234;
    cursor.right=0;run(m);cursor.right=1;run(m);
    CHECK(closed_pause==3 && WORD_AT(m+0xc4)==0x20); /* callback owns Back */
    WORD_AT(m+0x1c0)=0;WORD_AT(0x7000)=5;
    cursor.right=0;run(m);cursor.right=1;run(m);CHECK(closed_pause==3);
    WORD_AT(0x7000)=1;WORD_AT(0x761bb8)=1;
    cursor.right=0;run(m);cursor.right=1;run(m);CHECK(closed_pause==3);
    WORD_AT(0x761bb8)=UINT32_MAX;WORD_AT(0x761bbc)=0x5000;
    cursor.right=0;run(m);cursor.right=1;run(m);CHECK(closed_pause==3);
    WORD_AT(0x7000)=0;run(m);CHECK(!WORD_AT(m+0xc4) && !mode);
    WORD_AT(0x7000)=1;cursor.right=0;cursor.left=0;run(m);
    for(unsigned i=0;i<4;i++) {
        WORD_AT(m+0x128+i*16)=i;
        WORD_AT(m+0x12c+i*16)=0x6000+i;
        WORD_AT(m+0x130+i*16)=0;
    }
    WORD_AT(m+0x40)=8;cursor.wheel=-1;run(m);CHECK((early_held&0xf)==2);
    run(m);CHECK(!(early_held&0xf));WORD_AT(m+0x40)=0;
    cursor=(PcMenuPointer){295,652.5f,1280,720,1,0,0,2};
    capture_footer(m);CHECK(hovered==1 && cursor.wheel==2); /* draw never eats wheel */
    cursor.valid=0;capture_footer(m);CHECK(!hovered);cursor.valid=1;
    active=0;capture_footer(m);CHECK(!hovered);active=1;
    footer_enabled=0;capture_footer(m);CHECK(!hovered);footer_enabled=1;
    WORD_AT(m+0x130)=1;capture_footer(m);CHECK(!hovered);WORD_AT(m+0x130)=0;
    WORD_AT(m+0x40)=0x4000000;capture_footer(m);CHECK(!hovered);WORD_AT(m+0x40)=0;
    cursor.x=0;capture_footer(m);CHECK(!hovered);
    cursor.wheel=0;
    for(unsigned network=0;network<2;network++) for(unsigned i=0;i<4;i++) {
        WORD_AT(0x76b0fc)=network;
        cursor.left=0;cursor.x=640.f+(90.f+110.f*(float)i-320.f)*1.5f;
        cursor.y=435.f*1.5f;run(m);
        uint32_t selected=WORD_AT(m+0x198);
        unsigned refresh_before=online_refresh_clicks;
        cursor.left=1;run(m);
        CHECK(online_refresh_clicks==refresh_before+(i==2));
        CHECK(early_action==(0x10u<<i)); /* before tick callbacks, not just rows */
        const uint32_t masks[]={0x80,0x120,0x10,0x40};
        CHECK((early_source&masks[i])==masks[i]);
        CHECK(WORD_AT(m+0x198)==selected);
        run(m);CHECK(!early_action); /* held click never repeats */
        CHECK(online_refresh_clicks==refresh_before+(i==2));
    }
    WORD_AT(0x76b0fc)=0;
    cursor.left=0;run(m);footer_enabled=0;cursor.left=1;run(m);CHECK(!early_action);
    footer_enabled=1;cursor.left=0;run(m);WORD_AT(m+0x160)=2;
    cursor.left=1;run(m);CHECK(!early_action); /* now-hidden prompt */
    WORD_AT(m+0x160)=0;cursor.left=0;run(m);tick+=101;
    cursor.left=1;run(m);CHECK(!early_action); /* stale rendering */
    capture_footer(m);cursor.left=0;run(m);shape_w=4;shape_h=3;
    cursor.left=1;run(m);CHECK(!early_action); /* wait for redraw after resize */
    shape_w=16;shape_h=9;cursor.left=0;run(m);WORD_AT(m+0x40)=0x4000000;
    cursor.left=1;run(m);CHECK(!early_action); /* hidden footer */
    /* Themed renderers pack visible slots: hidden Select must not shift
     * Back/Player Progress onto the wrong action. */
    WORD_AT(m+0x40)=0;WORD_AT(m+0x130)=2;WORD_AT(m+0x168)=0x2d91f0;
    menu_mouse_footer_drawing=m;g_esi=0;g_esp=0x1800;
    WORD_AT(g_esp)=0x2d91b9;FLOAT_AT(g_esp+4)=300;FLOAT_AT(g_esp+8)=440;
    WORD_AT(g_esp+12)=0x6000;menu_mouse_footer_text();menu_mouse_footer_drawing=0;
    CHECK(menu_mouse_footer[1].x==300 && menu_mouse_footer[1].descriptor[0]==1);
    cursor.left=0;cursor.x=640;cursor.y=444*1.5f;run(m);
    cursor.left=1;run(m);CHECK(early_action==0x20);
    WORD_AT(m+0x40)=0;cursor.left=0;run(m);run(0x5000);cursor.left=1;
    run(0x5000);CHECK(!early_action); /* previous screen's footer is inert */
    /* Pause tabs belong to the parent, not the selectable row list. */
    WORD_AT(0x79094c)=1;WORD_AT(0x7000)=0x21;
    WORD_AT(0x761bbc)=0x7500;WORD_AT(0x7500+0x170)=m;
    WORD_AT(m+4)=0x524700;WORD_AT(0x5247c4)=0x524700;
    WORD_AT(0x5247c4+3*12)=0x524730;
    cursor=(PcMenuPointer){760,75,1280,720,1,0,0,0};run(m);
    g_ebp=0x1700;g_esp=0x1800;WORD_AT(g_esp)=0x2e51f9;
    WORD_AT(g_esp+0x2c)=4; /* generated EBP is local; shared EBP is unrelated */
    FLOAT_AT(g_esp+4)=390;FLOAT_AT(g_esp+8)=40;WORD_AT(g_esp+12)=0x6000;
    CHECK(menu_mouse_footer_text() && g_ebp==0x1700);
    cursor.left=1;run(m);
    CHECK(changed_tab==1 && WORD_AT(m+4)==0x524730 && WORD_AT(0x7000+0x264)==2);
    CHECK(FLOAT_AT(0x7000+0x260)==1.f && !WORD_AT(m+0xc4));
    run(m);CHECK(changed_tab==1); /* held click cannot change another tab */
    cursor.left=0;run(m);cursor.left=1;run(m);CHECK(changed_tab==1); /* stale source */
    WORD_AT(m+4)=0x524700;cursor.left=0;run(m);tick+=101;
    cursor.left=1;run(m);CHECK(changed_tab==1); /* stale draw */
    g_esp=0x1800;WORD_AT(g_esp)=0x2e51f9;menu_mouse_footer_text();
    cursor.left=0;run(m);WORD_AT(0x789640)=1;cursor.left=1;run(m);
    CHECK(changed_tab==1);WORD_AT(0x789640)=0;
    cursor.valid=0;g_esp=0x1800;CHECK(!menu_mouse_footer_text());cursor.valid=1;
    /* Nested dispatch must finish before its child is replaced. */
    cursor.left=0;run(m);cursor.left=1;
    g_esp=0x1000;WORD_AT(g_esp+4)=0x7500;
    pc_display_menu_mouse_dispatch(parent_dispatch);
    CHECK(changed_tab==2 && WORD_AT(m+4)==0x524730 && g_esp==0x1004);
    /* Profile footer: two independently hovered button tokens in one
       centered row, with remapped bindings measured by the game font. */
    WORD_AT(0x79094c)=101;WORD_AT(m+4)=0x4e8d54;
    WORD_AT(item+0x14)=(uint32_t)-4;WORD_AT(item+0x88)=m;
    WORD_AT(item+0x20)=0x6000;WORD_AT(item+0x28)=0x40e0004;
    strcpy((char *)&WORD_AT(0x6000),"\v2 Select  \v1 Back");
    measure_profile=1;WORD_AT(0x7e7260)=1;
    cursor=(PcMenuPointer){610,502.5f,1280,720,1,0,0,0};run(m);
    g_esp=0x1800;g_edi=m;g_esi=item;WORD_AT(g_esp)=0x763c3;
    FLOAT_AT(g_esp+4)=320;FLOAT_AT(g_esp+8)=330;
    WORD_AT(g_esp+12)=0x6000;WORD_AT(g_esp+16)=0x7f7f7f55;
    CHECK(menu_mouse_profile_text(profile_draw));
    CHECK(profile_y[0]==330 && profile_y[1]==330 && !menu_mouse_profile_icons);
    CHECK(profile_draws==2 && profile_colors[0]==0x405a7f55 && profile_colors[1]==0x7f7f7f55);
    CHECK(!strcmp(profile_labels[0],"\v2 Select") && !strcmp(profile_labels[1],"\v1 Back"));
    CHECK(profile_x[1]>profile_x[0]+40 && WORD_AT(0x7e7260)==1 && g_esp==0x1804);
    cursor.left=1;run(m);CHECK(early_action==0x10);
    cursor.left=0;cursor.x=670;run(m);cursor.left=1;run(m);CHECK(early_action==0x20);
    cursor.left=0;run(m);WORD_AT(item+0x28)|=1;cursor.left=1;run(m);CHECK(!early_action);
    g_esp=0x1800;CHECK(menu_mouse_profile_text(profile_draw)); /* disabled label still draws at its fitted baseline */
    WORD_AT(item+0x28)&=~1u;cursor.left=0;run(m);tick+=101;
    cursor.left=1;run(m);CHECK(!early_action); /* stale profile footer */
    /* The Delete hint and its hit area move together, without changing the
       native call frame or the controller layout. */
    strcpy((char *)&WORD_AT(0x6000),"\v3 Delete Profile");
    cursor=(PcMenuPointer){0};profile_draws=0;
    g_esp=0x1800;g_edi=m;g_esi=item;WORD_AT(g_esp)=0x763c3;
    FLOAT_AT(g_esp+4)=320;FLOAT_AT(g_esp+8)=330;
    WORD_AT(g_esp+12)=0x6000;WORD_AT(g_esp+16)=0x7f7f7f55;
    CHECK(menu_mouse_profile_text(profile_draw));
    CHECK(profile_draws==1 && profile_y[0]==332 && FLOAT_AT(0x1808)==330 && g_esp==0x1804);
    MenuMouseProfilePrompt *deletion=&menu_mouse_profile[3];
    CHECK(!menu_mouse_profile_contains(deletion,m,deletion->x+1,331,deletion->sw,deletion->sh));
    CHECK(menu_mouse_profile_contains(deletion,m,deletion->x+1,332,deletion->sw,deletion->sh));
    profile_keyboard=0;g_esp=0x1800;
    CHECK(!menu_mouse_profile_text(profile_draw) && menu_mouse_profile[3].y==330);
    profile_keyboard=1;
    cursor.left=0;run(m);WORD_AT(m+4)=0;cursor.left=1;run(m);CHECK(!early_action);
    CHECK(original_calls>10);
    audio_tests();
    music_slider_tests();
    setting_slider_tests();
    choice_tests();
    mapmaker_spinner_tests();
    team_tests();
    character_tests();
    map_browser_tests();
    briefing_tests();
    mapmaker_back_tests();
    settings_owner_tests();
    puts("PASS: menu pointer mapping, selection, click lifetime and gameplay isolation");
    return 0;
}
