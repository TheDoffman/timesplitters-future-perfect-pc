/* US 45410066: a height-scaled logical canvas for the 2D MapMaker editor.
 * A recorded canvas hint maps x=0..canvas_width before GPU clipping.
 * The render target remains 640x480; menus and picking use the same canvas.
 * Play, 3D preview, portrait and 4:3 keep their original canvas. */
#include <stdlib.h>
#include <math.h>
#include "graphics/ui_canvas.h"
#define TSFP_MAPMAKER_CANVAS 1
#define MAPMAKER_WIDESCREEN_SCENE 102
#define MAPMAKER_WIDESCREEN_CENTRE 2
static struct { int initialized, enabled; } mapmaker_widescreen;
static struct {
    int active,view_ready;
    uint32_t width,screen_width,bounds[4],scale_x,inverse_x,origin_x;
    unsigned views;
    struct { uint32_t address,words[3],width; } view[16];
    unsigned bound_mask;
} mapmaker_canvas;
static unsigned mapmaker_canvas_preview_depth;
static int mapmaker_canvas_draw_active(void)
{ return mapmaker_canvas.active && !mapmaker_canvas_preview_depth && WORD_AT(0x0079094Cu)==102u; }
/* 3116AD/311700 draw the small preview immediately after30CCD0, leaving
 * that frame's four integer edges on the caller stack. Match those fresh
 * bounds, not the preview camera's cached pre-resize rectangle. World-space
 * preview draws use the original640-wide GPU canvas, unlike the surrounding
 * expanded screen-space UI. Save only the eight temporary viewport words. */
/* The root HUD divides preview height by the expanded screen width although
 * its X metric remains proportional to640. Preserve the authored4:3 frame,
 * bottom anchor and width before both the border and preview consume it. */
static void mapmaker_canvas_preview_frame(uint32_t frame)
{
    if(!mapmaker_canvas.active || WORD_AT(0x0079094Cu)!=102u ||
       !guest_writable(frame,20) || (WORD_AT(frame)!=0x003116ADu && WORD_AT(frame)!=0x00311700u))return;
    int32_t l=(int32_t)WORD_AT(frame+4),t=(int32_t)WORD_AT(frame+8);
    int32_t r=(int32_t)WORD_AT(frame+12),b=(int32_t)WORD_AT(frame+16);
    if(l<0 || t<0 || r<l+8 || b<t+8 || r>(int32_t)mapmaker_canvas.width || b>480)return;
    float x=FLOAT_AT(0x007BA038u),y=FLOAT_AT(0x007BA188u);
    if(!isfinite(x) || !isfinite(y) || x<=0.f || y<=0.f || x>64.f || y>48.f)return;
    int32_t height=(int32_t)(x*22.f*.75f+y*2.f);
    if(height<8 || height>b)return;
    WORD_AT(frame+8)=(uint32_t)(b-height);
}
/* Tile picker tick316920 authors a180-unit model in the right half and draw
 *316B30 tail-calls32DBA0. Its cached X values are logical canvas coordinates;
 * the world viewport still consumes640-wide coordinates. Recompute the native
 * right-half centre on resize, preserving the authored model size/clip height. */
static uint32_t mapmaker_canvas_picker_rect(uint32_t menu,uint32_t saved[8])
{
    if(!mapmaker_canvas_draw_active() || !guest_writable(menu,0x23c) ||
       WORD_AT(menu+4u)!=0x0052DDFCu)return 0;
    uint32_t view=WORD_AT(0x00778D34u),width=mapmaker_canvas.width;
    if(width<640u || width>5120u || !guest_writable(view,0x24) ||
       !WORD_AT(view) || !guest_writable(0x0055FA40u,64))return 0;
    int32_t cy=(int32_t)WORD_AT(view+8u),clip_y=(int32_t)WORD_AT(view+0x18u);
    int32_t clip_h=(int32_t)WORD_AT(view+0x20u);
    if(cy<0 || cy>480 || clip_y<0 || clip_y>480 || clip_h<8 || clip_h>480)return 0;
    float k=640.f/(float)width;
    int32_t center=(int32_t)width-((int32_t)width/2-1)/2+3;
    int32_t rh=135,rw=180;
    if(rh>clip_h){rh=clip_h;rw=(int32_t)(rh*(4.f/3.f));}
    for(unsigned i=0;i<8;i++)saved[i]=WORD_AT(view+4u+i*4u);
    WORD_AT(view+4u)=WORD_AT(view+0x14u)=(uint32_t)floorf(center*k+.5f);
    WORD_AT(view+0xcu)=(uint32_t)floorf(rw*k+.5f);WORD_AT(view+0x10u)=(uint32_t)rh;
    WORD_AT(view+0x1cu)=(uint32_t)floorf(((float)width*.5f-1.f)*k+.5f);
    return view;
}
static uint32_t mapmaker_canvas_preview_rect(uint32_t frame,uint32_t saved[8])
{
    if(!mapmaker_canvas.active || WORD_AT(0x0079094Cu)!=102u ||
       !guest_writable(frame,20) || (WORD_AT(frame)!=0x003116B2u && WORD_AT(frame)!=0x00311705u))return 0;
    int32_t l=(int32_t)WORD_AT(frame+4),t=(int32_t)WORD_AT(frame+8);
    int32_t r=(int32_t)WORD_AT(frame+12),b=(int32_t)WORD_AT(frame+16);
    uint32_t view=WORD_AT(0x00778D34u);
    if(l<0 || t<0 || r<l+8 || b<t+8 || r>(int32_t)mapmaker_canvas.width || b>480 ||
       !guest_writable(view,0x24) || !guest_writable(0x0055FA40u,64))return 0;
    float k=640.f/(float)mapmaker_canvas.width;
    /* 3077F2..3078B9 authors22 X units of content; the border adds one
     * X/Y unit per side. Keep that native inset for models AND arrows. */
    float x=FLOAT_AT(0x007BA038u);
    if(!isfinite(x) || x<=0.f || x>64.f)return 0;
    int32_t rw=(int32_t)(x*22.f),rh=(int32_t)(x*22.f*.75f);
    if(rw<4 || rh<4 || rw>r-l || rh>b-t)return 0;
    l=(int32_t)floorf(l*k+.5f);r=(int32_t)floorf(r*k+.5f);
    rw=(int32_t)floorf(rw*k+.5f);
    for(unsigned i=0;i<8;i++)saved[i]=WORD_AT(view+4u+i*4u);
    WORD_AT(view+4)=WORD_AT(view+0x14)=(uint32_t)((l+r)/2);
    WORD_AT(view+8)=WORD_AT(view+0x18)=(uint32_t)((t+b)/2);
    WORD_AT(view+0xc)=(uint32_t)rw;WORD_AT(view+0x10)=(uint32_t)rh;
    WORD_AT(view+0x1c)=(uint32_t)rw;WORD_AT(view+0x20)=(uint32_t)rh;
    return view;
}
/* 00334EB0 caches ten animated HUD widgets at 778A00 (stride48).
 * Rebase the initializer's affine X expressions, including offscreen endpoints,
 * without resetting visibility, animation clocks or editor state. Slot0 startX
 * records the actual initializer canvas; slot2 width records its percent origin.
 * Reading these bases also handles a fresh initialization while already wide. */
static void mapmaker_canvas_widgets(uint32_t width)
{
    if(WORD_AT(0x0079094Cu)!=102u || !guest_writable(0x00778A00u,0x2D0))return;
    float old_width=FLOAT_AT(0x00778A04u);
    float origin=FLOAT_AT(0x00778AACu)-6.4f*FLOAT_AT(0x004785CCu);
    if(!isfinite(old_width) || old_width<640.f || old_width>5120.f || !isfinite(origin))return;
    float dw=(float)width-old_width,dx=((float)width-640.f)*.5f-origin;
    if(fabsf(dw)<.001f && fabsf(dx)<.001f)return;
    for(unsigned i=0;i<10;i++) {
        uint32_t w=0x00778A00u+i*0x48u;
        float start=0,target=0,exit=0,size=0;
        if(i==0 || i==1 || i==3 || i==4 || i==6) {
            start=dw;target=exit=dw-dx;size=dx;
        } else if(i==2 || i==5) {start=-dx;size=dx;}
        else if(i==8) {start=exit=dw;}
        else if(i==9) {size=dx;}
        uint32_t state=WORD_AT(w);
        if(i!=9 && (state==1u || state==2u)) {
            float phase=FLOAT_AT(w+0x34u);
            if(isfinite(phase) && phase>=0.f && phase<=1.f) {
                float from=state==1u?start:exit;
                FLOAT_AT(w+0x24u)+=from+(target-from)*sqrtf(phase);
            }
        }
        FLOAT_AT(w+4u)+=start;FLOAT_AT(w+0xCu)+=target;
        FLOAT_AT(w+0x14u)+=exit;FLOAT_AT(w+0x1Cu)+=size;
    }
}
int pc_mapmaker_canvas_active(void)
{ return mapmaker_canvas.active && WORD_AT(0x0079094Cu)==102u; }
static int mapmaker_widescreen_active(void)
{
    if(!mapmaker_widescreen.initialized) {
        const char *v=getenv("TSFP_MAPMAKER_WIDESCREEN");
        mapmaker_widescreen.initialized=1;
        mapmaker_widescreen.enabled=!(v && v[0]=='0' && !v[1]);
    }
    return mapmaker_widescreen.enabled &&
        (int32_t)WORD_AT(0x0079094Cu)==MAPMAKER_WIDESCREEN_SCENE && pc_display_wide_now();
}
/* Cell->pixel (00308B10) and its picking inverse (002F8140) stay paired.
 * Preserve the map centre and vertical zoom when only output width changes. */
static void mapmaker_canvas_grid(void)
{
    if(!mapmaker_canvas.active || !guest_writable(0x00783CC0u,0x270))return;
    float left=FLOAT_AT(0x00783DD8u),w=FLOAT_AT(0x00783DE0u),ppc=FLOAT_AT(0x00783F28u);
    if(!isfinite(left) || !isfinite(w) || !isfinite(ppc) || w<=0 || ppc<=0)return;
    float cx=left+w*.5f;w=(float)mapmaker_canvas.width/ppc;
    WORD_AT(0x00783DE4u)=mapmaker_canvas.width;
    FLOAT_AT(0x00783DE0u)=w;FLOAT_AT(0x00783DD8u)=cx-w*.5f;FLOAT_AT(0x00783DC0u)=cx+w*.5f;
    FLOAT_AT(0x00783F2Cu)=ppc;FLOAT_AT(0x00783DD4u)=1.f/ppc;
    mapmaker_canvas.view_ready=1;
}
static void mapmaker_canvas_restore(void)
{
    if(!mapmaker_canvas.active)return;
    mapmaker_canvas_widgets(mapmaker_canvas.screen_width);
    if(WORD_AT(0x0079094Cu)==102u && mapmaker_canvas.view_ready &&
       WORD_AT(0x00783DE4u)==mapmaker_canvas.width) {
        uint32_t wide=mapmaker_canvas.width;
        mapmaker_canvas.width=mapmaker_canvas.screen_width;mapmaker_canvas_grid();mapmaker_canvas.width=wide;
    }
    if(WORD_AT(0x004E8CF0u)==mapmaker_canvas.width)WORD_AT(0x004E8CF0u)=mapmaker_canvas.screen_width;
    for(unsigned n=0;n<mapmaker_canvas.views;n++) {
        uint32_t v=mapmaker_canvas.view[n].address;
        if(guest_writable(v,0x24) && WORD_AT(v+12u)==mapmaker_canvas.view[n].width)
            for(unsigned i=0;i<3;i++)WORD_AT(v+4u+i*4u)=mapmaker_canvas.view[n].words[i];
    }
    mapmaker_canvas.views=0;
    if(FLOAT_AT(0x007BA180u)==((float)mapmaker_canvas.width-640.f)*.5f)WORD_AT(0x007BA180u)=mapmaker_canvas.origin_x;
    if(FLOAT_AT(0x007BA038u)==6.4f)WORD_AT(0x007BA038u)=mapmaker_canvas.scale_x;
    if(FLOAT_AT(0x007BA18Cu)==1.f/6.4f)WORD_AT(0x007BA18Cu)=mapmaker_canvas.inverse_x;
    for(unsigned i=0;i<4;i++) {
        uint32_t b=0x007BA260u+i*0x1E0u;
        if((mapmaker_canvas.bound_mask&(1u<<i)) && guest_writable(b,0x58) && FLOAT_AT(b+0x50u)==(float)mapmaker_canvas.width)
            WORD_AT(b+0x50u)=mapmaker_canvas.bounds[i];
    }
    mapmaker_canvas.active=0;mapmaker_canvas.view_ready=0;mapmaker_canvas.width=0;
    pc_display_ui_canvas_reset();
}
static void mapmaker_canvas_tick(void)
{
    float scale=pc_display_hud_scale();
    uint32_t editor=WORD_AT(0x007844A8u),v=WORD_AT(0x007E71C8u);
    if(!mapmaker_widescreen_active() || !(scale>0.f && scale<1.f) || !isfinite(scale) || scale<.125f ||
       !guest_writable(editor,0x260) || (WORD_AT(editor+0x25Cu)&0x02000000u) || WORD_AT(0x004E8CF4u)!=480u) {
        mapmaker_canvas_restore();return;
    }
    /* Menu layout, grid and input visit different view objects. A temporary
     * partial view must not tear down the editor's logical screen canvas. */
    if(!guest_writable(v,0x24) || WORD_AT(v)!=0 || WORD_AT(v+0x14u)!=0 || WORD_AT(v+0x20u)!=480u)return;
    uint32_t width=(uint32_t)floorf(640.f/scale+.5f);
    if(mapmaker_canvas.active && WORD_AT(0x004E8CF0u)!=mapmaker_canvas.width && WORD_AT(0x004E8CF0u)!=640u) {
        mapmaker_canvas_restore();return;
    }
    if(!mapmaker_canvas.active) {
        if(WORD_AT(0x004E8CF0u)!=640u || WORD_AT(v+12u)!=640u || !guest_writable(0x007BA180u,4))return;
        mapmaker_canvas.screen_width=WORD_AT(0x004E8CF0u);
        mapmaker_canvas.origin_x=WORD_AT(0x007BA180u);
        mapmaker_canvas.scale_x=WORD_AT(0x007BA038u);mapmaker_canvas.inverse_x=WORD_AT(0x007BA18Cu);
        mapmaker_canvas.bound_mask=0;
        for(unsigned i=0;i<4;i++) {
            uint32_t b=0x007BA260u+i*0x1E0u;
            if(guest_writable(b,0x58) && (FLOAT_AT(b+0x50u)==639.f || FLOAT_AT(b+0x50u)==640.f)) {
                mapmaker_canvas.bounds[i]=WORD_AT(b+0x50u);mapmaker_canvas.bound_mask|=1u<<i;
            }
        }
        mapmaker_canvas.active=1;
    }
    int changed=mapmaker_canvas.width!=width;mapmaker_canvas.width=width;
    unsigned slot;
    for(slot=0;slot<mapmaker_canvas.views && mapmaker_canvas.view[slot].address!=v;slot++) {}
    if(slot==mapmaker_canvas.views && slot==16) {mapmaker_canvas_restore();return;}
    if(slot==mapmaker_canvas.views && slot<16 && WORD_AT(v+12u)==640u) {
        mapmaker_canvas.view[slot].address=v;mapmaker_canvas.view[slot].width=640u;
        for(unsigned i=0;i<3;i++)mapmaker_canvas.view[slot].words[i]=WORD_AT(v+4u+i*4u);
        mapmaker_canvas.views++;
    }
    mapmaker_canvas_widgets(width);
    WORD_AT(0x004E8CF0u)=width;
    for(unsigned n=0;n<mapmaker_canvas.views;n++) {
        uint32_t view=mapmaker_canvas.view[n].address;
        if(!guest_writable(view,0x24) || WORD_AT(view)!=0 || WORD_AT(view+0x14u)!=0 || WORD_AT(view+0x20u)!=480u ||
           (WORD_AT(view+12u)!=mapmaker_canvas.view[n].width && WORD_AT(view+12u)!=640u))continue;
        WORD_AT(view+4u)=width-1u;WORD_AT(view+8u)=width/2u;WORD_AT(view+12u)=width;
        mapmaker_canvas.view[n].width=width;
    }
    FLOAT_AT(0x007BA180u)=((float)width-640.f)*.5f;
    FLOAT_AT(0x007BA038u)=6.4f;FLOAT_AT(0x007BA18Cu)=1.f/FLOAT_AT(0x007BA038u);
    for(unsigned i=0;i<4;i++)if(mapmaker_canvas.bound_mask&(1u<<i))FLOAT_AT(0x007BA260u+i*0x1E0u+0x50u)=(float)width;
    if(changed || !mapmaker_canvas.view_ready)mapmaker_canvas_grid();
}
/* ui_place flushes deferred draws/clips at scope boundaries. Full-screen
 * effects retain STRETCH; other editor draws share the logical canvas. */
static int mapmaker_canvas_placement(int placement)
{ return mapmaker_canvas_draw_active() && placement!=1?1:placement; }
/* The original camera may already consume the expanded guest view. Match
 * the output aspect once, including frames where its old matrix is rebuilt. */
float pc_mapmaker_canvas_camera_factor(float factor,float original_aspect)
{
    uint32_t v=WORD_AT(0x007E71C8u);
    if(!pc_mapmaker_canvas_active() || !isfinite(original_aspect) || original_aspect<=0.f ||
       !guest_writable(v,0x24) || WORD_AT(v)!=0 || WORD_AT(v+0x14u)!=0 ||
       WORD_AT(v+12u)!=mapmaker_canvas.width || WORD_AT(v+0x20u)!=480u)return factor;
    return factor*(4.f/3.f)/original_aspect;
}
/* WRAP 00080EA0: menu dispatch recomputes its percent-to-pixel transform
 * from an authored 640x480 rectangle, independently of the draw view.
 * Translate its origin; widening its percent scale stretches tile thumbnails
 * and enlarges 3D toolbar icons. The field alone consumes the extra width. */
void pc_mapmaker_canvas_layout(void (*original)(void))
{
    uint32_t frame=g_esp;
    mapmaker_canvas_tick();
    if(!pc_mapmaker_canvas_active() || !guest_writable(frame,20) ||
       FLOAT_AT(frame+4)!=0.f || FLOAT_AT(frame+8)!=0.f ||
       FLOAT_AT(frame+12)!=640.f || FLOAT_AT(frame+16)!=480.f) {original();return;}
    uint32_t left=WORD_AT(frame+4),right=WORD_AT(frame+12);
    float offset=((float)mapmaker_canvas.width-640.f)*.5f;
    FLOAT_AT(frame+4)=offset;FLOAT_AT(frame+12)=offset+640.f;
    original();WORD_AT(frame+4)=left;WORD_AT(frame+12)=right;
}
/* WRAP sub_00308F40: original reset fits a fixed horizontal span. Preserve
 * its 4:3 vertical zoom and expose the additional horizontal workspace. */
void pc_mapmaker_canvas_view(void (*original)(void))
{
    mapmaker_canvas_tick();
    if(mapmaker_canvas.active)WORD_AT(0x00783DE4u)=mapmaker_canvas.width;
    original();
    if(!mapmaker_canvas.active)return;
    float factor=(float)mapmaker_canvas.width/640.f;
    float top=FLOAT_AT(0x00783CC0u),h=FLOAT_AT(0x00783DDCu);
    if(!isfinite(h) || h<=0)return;
    FLOAT_AT(0x00783CC0u)=top+h*.5f-h*factor*.5f;FLOAT_AT(0x00783DDCu)=h*factor;
    FLOAT_AT(0x00783DCCu)=FLOAT_AT(0x00783CC0u)+h*factor;
    FLOAT_AT(0x00783F28u)/=factor;FLOAT_AT(0x00783F20u)*=factor;
    mapmaker_canvas_grid();
}
static void mapmaker_widescreen_scope(void (*original)(void),uint32_t tag)
{
    mapmaker_canvas_tick();
    if(!mapmaker_widescreen_active()) { original();return; }
    pc_display_ui_scope(original,mapmaker_canvas.active?3:MAPMAKER_WIDESCREEN_CENTRE,tag);
}
void pc_mapmaker_grid_view(void (*original)(void)) { mapmaker_widescreen_scope(original,0x00310A20u); }
void pc_mapmaker_grid_lines(void (*original)(void)) { mapmaker_widescreen_scope(original,0x0030A550u); }
