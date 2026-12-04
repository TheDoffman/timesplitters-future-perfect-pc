/* US 45410066 UI groups. Placement values are the renderer's AUTO=0, STRETCH=1,
 * CENTRE=2, LEFT=3, RIGHT=4, SIDE=5 ABI. Keep complete widgets together;
 * the renderer applies the same anchor to their viewport and scissors. */
extern void sub_00022FF0(void), sub_001CDAE0(void), sub_0001C5D0(void);
extern void host_SetTwoDPlacement(int placement,uint32_t tag);
#include "pc_ui_layout.h"
static RECOMP_TLS int ui_placement, radar_group, health_group;
static RECOMP_TLS uint32_t ui_tag;
static void ui_place(int placement,uint32_t tag)
{
    int resolved=placement;
#ifdef TSFP_MAPMAKER_CANVAS
    resolved=mapmaker_canvas_placement(placement);
#endif
    /* Flush guest sprite batches before changing their recorded placement.
       Host state alone would move the preceding batch with the next widget. */
    guest_call(sub_00022FF0,0);
#ifdef TSFP_MAPMAKER_CANVAS
    host_SetTwoDPlacement(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG |
        (mapmaker_canvas_draw_active() && placement!=1 ? mapmaker_canvas.width : 0u));
#endif
    host_SetTwoDPlacement(resolved,tag);
    ui_placement=placement;ui_tag=tag;
}
/* Leaving an expanded canvas must flush its last batch at the old placement,
 * then restore AUTO for the next scene. Input/frame hooks retain guest ABI. */
void pc_display_ui_canvas_reset(void)
{
#ifdef TSFP_MAPMAKER_CANVAS
    GuestRegisters r;save_registers(&r);
#endif
    ui_place(0,0);
#ifdef TSFP_MAPMAKER_CANVAS
    restore_registers(&r);
#endif
}

void pc_mapmaker_tile_frame(void (*original)(void))
{
#ifdef TSFP_MAPMAKER_CANVAS
    mapmaker_canvas_preview_frame(g_esp);
#endif
    original();
}

void pc_mapmaker_tile_preview(void (*original)(void))
{
#ifdef TSFP_MAPMAKER_CANVAS
    uint32_t saved[8],view=mapmaker_canvas_preview_rect(g_esp,saved);
    /*316B30(menu) tail-jumps here without removing its real menu argument.
     * Unlike30B480, this path therefore has a verified menu at frame+4.
     * The descriptor guard rejects other callers;774B0 would return the
     * type1 parent instead of this type0 picker. */
    if(!view && mapmaker_canvas_draw_active() && guest_writable(g_esp,8))
        view=mapmaker_canvas_picker_rect(WORD_AT(g_esp+4u),saved);
    if(!view) {original();return;}
    int placement=ui_placement;uint32_t tag=ui_tag;
    ++mapmaker_canvas_preview_depth;ui_place(1,0x0032DBA0u);
    /* The inherited editor lens already includes Hor+. Undo that widening
     * for this contained4:3 image, using the guest setter for GPU/cache parity. */
    const uint32_t projection=0x0055FA40u;
    uint32_t lens=WORD_AT(projection);
    FLOAT_AT(projection)*=(float)mapmaker_canvas.width/640.f;
    guest_call(sub_0001C5D0,1,projection);
    original();
    guest_call(sub_00022FF0,0);
    WORD_AT(projection)=lens;
    guest_call(sub_0001C5D0,1,projection);
    for(unsigned i=0;i<8;i++)WORD_AT(view+4u+i*4u)=saved[i];
    --mapmaker_canvas_preview_depth;ui_place(placement,tag);
#else
    original();
#endif
}


/* Pause capture/filter taps and its animated backdrop are texture pixels,
 * including quarter-size rectangles that must not inherit centered HUD
 * placement. Preserve the native viewport/UVs and restore the menu scope. */
static RECOMP_TLS unsigned pause_glass_depth;
void pc_display_pause_glass(void (*original)(void),uint32_t tag)
{
    if(tag==0x002F3460u) {
        /* The backdrop also draws the native header. Only its picture blit
         * below is a texture-space pass; retain the enclosing text scope. */
        pause_glass_depth++;original();pause_glass_depth--;return;
    }
    int old=ui_placement;uint32_t old_tag=ui_tag;
    ui_place(1,tag);
    original();
    ui_place(old,old_tag);
}

/* US sub_000C8120 composes a camera before its optional texture copy.
 * Camera flag 8 identifies a texture feed; flag 0x400000 renders it into a
 * corner of the back buffer and copies that corner instead of binding an RT.
 * Such a pass still has g_cur_rt == NULL. Its logo, scanlines and alpha mask
 * are texture pixels, not HUD widgets: keep every layer in guest coordinates.
 * Restore the enclosing placement after flushing the final feed batch. */
/* Run original with all of its 2D draws at one placement, then restore the
 * enclosing one. Nested scopes (a full-canvas fade inside) restore to this. */
void pc_display_ui_scope(void (*original)(void),int placement,uint32_t tag)
{
    int old=ui_placement;uint32_t old_tag=ui_tag;
    ui_place(placement,tag);
    original();
    ui_place(old,old_tag);
}

void pc_display_camera_feed(void (*original)(void))
{
    uint32_t camera=WORD_AT(0x007B0CC0u);
    int old=ui_placement;uint32_t old_tag=ui_tag;
    int feed=guest_writable(camera,0x224u) &&
        (WORD_AT(camera+0x21Cu)&9u)==9u;
    if(feed)ui_place(1,0x000C8120u);
    original();
    if(feed)ui_place(old,old_tag);
}

void pc_display_radar_begin(void)
{
    /* The radar routine first draws world target markers. Only its later
       HUD disc and all following blips belong at the top-right corner. */
    if(radar_group)ui_place(4,0x00133AB0u);
}
void pc_display_health_side(void)
{
    /* sub_0013AB60 emits three passes over each side. At this primitive
       allocation call, its side index is above four arguments + return PC.
       Change placement only between halves, never inside an open batch. */
    if(health_group) {
        int side=WORD_AT(g_esp+0x34u)==0?3:4;
        if(side!=ui_placement)ui_place(side,0x0013AB60u);
    }
}
void pc_display_health(void (*original)(void))
{
    uint32_t view=WORD_AT(0x007E71C8u),frame=g_esp,saved;
    int old=ui_placement,old_health=health_group;
    uint32_t old_tag=ui_tag;
    float scale,x,y,left,top,right,bottom,adjusted;
    if(pc_ui_hide_results_health(WORD_AT(frame),WORD_AT(0x007de30cu),
                                (WORD_AT(0x007de454u)>>8)&0xffu)) {
        g_esp+=4u;return;
    }
    if(guest_call(sub_001CDAE0,0)!=1 || !guest_writable(view,0x24)) {
        original();return;
    }
    saved=WORD_AT(frame+16u);memcpy(&scale,&saved,4);
    uint32_t xb=WORD_AT(frame+8u),yb=WORD_AT(frame+12u);
    memcpy(&x,&xb,4);memcpy(&y,&yb,4);
    left=(float)(int32_t)WORD_AT(view);top=(float)(int32_t)WORD_AT(view+0x14u);
    right=(float)(int32_t)WORD_AT(view+4u)+1;bottom=(float)(int32_t)WORD_AT(view+0x18u)+1;
    x+=(float)(int32_t)WORD_AT(view+8u)-left;
    y+=(float)(int32_t)WORD_AT(view+0x1Cu)-top;
    adjusted=pc_ui_health_scale(scale,left,top,right,bottom,x,y);
    memcpy(&WORD_AT(frame+16u),&adjusted,4);
    health_group=pc_display_wide_now() && pc_display_hud_scale()<1.f;
    ui_place(2,0x0013AB60u); /* Directional hit marker stays centred. */
    original();
    ui_place(old,old_tag);
    health_group=old_health;WORD_AT(frame+16u)=saved;
}
void pc_display_ui(void (*original)(void),uint32_t tag)
{
    int old=ui_placement,old_radar=radar_group,placement=0;
    uint32_t old_tag=ui_tag;
    if(!pc_display_wide_now() || pc_display_hud_scale()>=1.f || guest_call(sub_001CDAE0,0)!=1) {
        original();return; /* Preserve the existing split-screen layout. */
    }
    switch(tag) {
    case 0x001334D0u: /* Ammo: fifth argument identifies the right-hand gun. */
        placement=WORD_AT(g_esp+20)==1?4:3;break;
    case 0x00133AB0u: radar_group=1;break;
    case 0x00142D10u:
        /* Fit the complete marker around its projected target, not the
           screen centre. The renderer retains the outline's anchor for text. */
        placement=2;break;
    case 0x001358A0u: placement=5;break; /* Zoom controls; centre graphic stays centred. */
    case 0x0012E3F0u: /* Arcade RANK and SCORE share one horizontal layout. */
        /* The original compositor moves RANK into SCORE's vacated space.
           Giving only RANK a left anchor shifts SCORE toward it on widescreen. */
        if(WORD_AT(g_esp)!=0x0012EC8Bu && WORD_AT(g_esp)!=0x0012EA9Bu){original();return;}
        placement=3;break;
    case 0x0012DBA0u: /* Arcade's local player name, measured from the left inset. */
    case 0x0013FC50u: /* Story date/title, including all outline/shadow passes. */
    case 0x0012F670u: case 0x0014B930u: case 0x001409C0u: placement=3;break;
    default:original();return;
    }
    if(placement)ui_place(placement,tag);
    original();
    ui_place(old,old_tag);
    radar_group=old_radar;
}

/* Mounted-gun / switch-camera view on a wider-than-4:3 output.
 * The 3D view is already Hor+ (pc_display_camera; mode 0x80 logs aspect
 * 1.768 at 16:9). HUD mode 10 (table 0x004E6900 + 10 * 0x1C: update
 * sub_0012E100, draw sub_0014BFF0) then frames it: from 0x0014C281, single
 * view only, black 0x7F bars around an inset 3% of the view width
 * (0x00475CF8) by 15% of its height (0x004765E0), a green tint, a 0x1E
 * camera tint (sub_00242EE0 guns), scanlines every 3 px, corner brackets
 * (texture 0x11B), labels and a meter. AUTO placement fits every piece
 * narrower than the canvas into the centred 4:3 box, so the frame boxed the
 * view at 4:3 with an untinted world on both sides. While sub_0014BFF0 runs on
 * a wide single full view, its sub_0001EFB0 / sub_0001F090 primitives draw
 * STRETCH with pc_ui_viewfinder_x and its sub_00041DC0 labels at the matching
 * edge placement (pc_ui_viewfinder_text): the frame meets the window edges,
 * thicknesses and bracket shapes keep 4:3 proportions. The aim reticle before
 * 0x0014C281 and the tail crosshair (sub_00135620) are unchanged.
 * sub_0012E100 also raises view effect +0x5C (camera guns +0x50 a tick);
 * sub_000FE990 draws it as static tiles (sub_000F8DC0, texture 0x336), also
 * fitted into the 4:3 box: pc_display_view_static covers the window at the
 * original texel size and leaves the guest random sequence as the original
 * draw would. 4:3, narrower, split and partial views keep stock placement.
 * TSFP_CAMERA_WIDESCREEN=0 restores it everywhere. */
#define VIEWFINDER_FIRST 0x0014C281u
#define VIEWFINDER_END 0x0014C962u
static RECOMP_TLS int viewfinder_on;
static int camera_widescreen_enabled(void)
{
    static int state=-1;
    if(state<0) {
        const char *v=getenv("TSFP_CAMERA_WIDESCREEN");
        state=!(v && v[0]=='0' && !v[1]);
    }
    return state;
}
/* One complete wide single view: what the frame, static and fades require. */
static int camera_full_view(void)
{
    uint32_t view=WORD_AT(0x007E71C8u);
    float k=pc_display_hud_scale();
    return camera_widescreen_enabled() && pc_display_wide_now() && k>0.f && k<1.f &&
        guest_call(sub_001CDAE0,0)==1 && guest_writable(view,0x24) &&
        WORD_AT(view)==0 && (WORD_AT(view+4u)==639 || WORD_AT(view+4u)==640) &&
        WORD_AT(view+0x14u)==0 && (WORD_AT(view+0x18u)==479 || WORD_AT(view+0x18u)==480);
}
static int viewfinder_caller(uint32_t caller)
{
    return viewfinder_on && caller>=VIEWFINDER_FIRST && caller<VIEWFINDER_END;
}
/* Integer x0/x1 at frame+4/+12: sub_0001EFB0 (x0,y0,x1,y1,colour) and
 * sub_0001F090 (x0,y0,x1,y1,u0,v0,u1,v1,colour). */
static int viewfinder_primitive(void (*original)(void))
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),saved[2]={WORD_AT(frame+4u),WORD_AT(frame+12u)};
    int32_t x[2]={(int32_t)saved[0],(int32_t)saved[1]};
    int old=ui_placement;uint32_t old_tag=ui_tag;
    if(!viewfinder_caller(caller))return 0;
    pc_ui_viewfinder_x(x,pc_display_hud_scale());
    ui_place(1,caller);
    WORD_AT(frame+4u)=(uint32_t)x[0];WORD_AT(frame+12u)=(uint32_t)x[1];
    original();
    ui_place(old,old_tag);
    WORD_AT(frame+4u)=saved[0];WORD_AT(frame+12u)=saved[1];
    return 1;
}
/* sub_00041DC0 (x float, y float, text, ...): fit glyphs, anchor the label. */
static int viewfinder_label(void (*original)(void))
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),bits=WORD_AT(frame+4u);
    int old=ui_placement;uint32_t old_tag=ui_tag;float x;
    if(!viewfinder_caller(caller))return 0;
    memcpy(&x,&bits,4);
    if(!isfinite(x))return 0;
    ui_place(pc_ui_viewfinder_text(x),caller);
    original();
    ui_place(old,old_tag);
    return 1;
}
/* One line per change while a mounted gun/camera view is up, capped. */
static void camera_view_log(const char *path,uint32_t extra)
{
    static uint32_t last[4];static unsigned logs;
    uint32_t actor=WORD_AT(0x007B0C7Cu),camera=WORD_AT(0x007B0CC0u),view=WORD_AT(0x007E71C8u);
    uint32_t mode=0,gun=0,kind=0,width=0,height=0,hud=0;
    float px=0.f,py=0.f;
    if(guest_writable(actor,0x118))mode=WORD_AT(actor+0x114u);
    if(guest_writable(actor,0x18)) {
        uint32_t c=WORD_AT(actor+0x14u);
        if(guest_writable(c,0x80)) {
            uint32_t e=WORD_AT(c+0x7Cu);
            if(guest_writable(e,0xC18))gun=WORD_AT(e+0xC14u);
        }
    }
    if(gun && guest_writable(gun,0x80)) {
        uint32_t data=WORD_AT(gun+0x7Cu);
        if(guest_writable(data,0x14))kind=WORD_AT(data+0x10u);
    }
    if(guest_writable(view,0x24)) {
        width=WORD_AT(view+4u)-WORD_AT(view)+1u;height=WORD_AT(view+0x18u)-WORD_AT(view+0x14u)+1u;
    }
    if(guest_writable(camera,0x208)) {
        uint32_t m=WORD_AT(camera+0x204u);
        if(guest_writable(m,0x18)){memcpy(&px,&WORD_AT(m),4);memcpy(&py,&WORD_AT(m+0x14u),4);}
    }
    {float k=pc_display_hud_scale();memcpy(&hud,&k,4);}
    uint32_t key[4]={(uint32_t)(uintptr_t)path^mode<<8,gun^kind<<24,width<<16^height^hud,extra};
    if(logs>=32u || !memcmp(key,last,sizeof key))return;
    memcpy(last,key,sizeof key);logs++;
    float k;memcpy(&k,&hud,4);
    fprintf(stderr,"[PC-DISPLAY] Camera view: %s; scene %d, player mode 0x%X, gun 0x%08X kind %u, "
            "viewport %ux%u, hud scale %.4f, projection x/y %.4f/%.4f (aspect %.4f), detail 0x%X\n",
            path,(int32_t)WORD_AT(0x0079094Cu),(unsigned)mode,(unsigned)gun,(unsigned)kind,
            (unsigned)width,(unsigned)height,k,px,py,px!=0.f?py/px:0.f,(unsigned)extra);
}
/* WRAP sub_0014BFF0: HUD mode 10 draw (mounted gun / camera viewfinder). */
void pc_display_viewfinder(void (*original)(void))
{
    int old=viewfinder_on;
    if(!camera_full_view()) {
        camera_view_log(camera_widescreen_enabled()?"viewfinder stock (4:3, split or partial view)":
                        "viewfinder stock (TSFP_CAMERA_WIDESCREEN=0)",0);
        original();return;
    }
    camera_view_log("viewfinder frame fills the window (edge-anchored STRETCH)",0);
    viewfinder_on=1;
    original();
    viewfinder_on=old;
}
/* WRAP sub_000F8DC0 (texture, x0, y0, x1, y1, alpha): remote-view static. */
void pc_display_view_static(void (*original)(void))
{
    uint32_t frame=g_esp,texture=WORD_AT(frame+4u),table=WORD_AT(0x004B85C8u),record=0,size=0;
    int32_t x0=(int32_t)WORD_AT(frame+8u),y0=(int32_t)WORD_AT(frame+12u);
    int32_t x1=(int32_t)WORD_AT(frame+16u),y1=(int32_t)WORD_AT(frame+20u);
    if(!camera_full_view() || x0!=0 || y0!=0 || (x1!=639 && x1!=640) || (y1!=479 && y1!=480) ||
       !guest_writable(table,0x10) || (int32_t)texture<=(int32_t)WORD_AT(table+8u) ||
       (int32_t)texture>=(int32_t)WORD_AT(table+0xCu) ||
       !guest_writable(0x004E7950u,8) || !guest_writable(0x007497C8u,4)) {
        original();return;
    }
    record=WORD_AT(table)+texture*0x34u;
    if(!guest_writable(record,0x2C)){original();return;}
    size=WORD_AT(record+0x24u);
    unsigned w=size>>16,h=WORD_AT(record+0x28u)>>16,tile=pc_ui_noise_tile(w,pc_display_hud_scale());
    if(!w || !h || tile==w){original();return;}
    uint32_t lo=WORD_AT(0x004E7950u),hi=WORD_AT(0x004E7954u),count=WORD_AT(0x007497C8u);
    uint32_t calls=2u*pc_ui_noise_steps(x0,x1,w)*pc_ui_noise_steps(y0,y1,h);
    int old=ui_placement;uint32_t old_tag=ui_tag;
    camera_view_log("view static covers the window (STRETCH, tile width scaled)",texture<<16|w<<8|tile);
    ui_place(1,0x000F8DC0u);
    WORD_AT(record+0x24u)=(size&0xFFFFu)|(uint32_t)tile<<16;
    original();
    ui_place(old,old_tag); /* Flush while the record still says the tile width. */
    WORD_AT(record+0x24u)=size;
    /* The extra tiles used extra random numbers; leave the sequence where
       the original tiling would have. */
    pc_ui_rand_advance(&lo,&hi,&count,calls);
    WORD_AT(0x004E7950u)=lo;WORD_AT(0x004E7954u)=hi;WORD_AT(0x007497C8u)=count;
}

/* Verified US full-screen fade call sites. Scope the solid rectangle itself:
 * a fade can follow proportional UI in the same deferred sprite batch. Keep
 * opacity, blend state and guest geometry intact, and flush at both boundaries. */
int pc_display_transition_overlay(void (*original)(void))
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),view=WORD_AT(0x007E71C8u);
    int loading_band=0;
    if(viewfinder_primitive(original))return 1;
    switch(caller) {
    case 0x0006F227u: case 0x0006F264u: case 0x0006F2F0u:
    case 0x0006F381u: case 0x0006F3ABu: /* Story fades/tints and blackout. */
    case 0x000FEA07u: /* Additive gameplay white flash (sub_000FE990). */
    case 0x00137E6Fu: /* Camera-gun remote view dimming (sub_00137E30). */
    case 0x00070755u: /* Loading/startup blackout. */
    case 0x001CF429u: case 0x001CF5E5u: /* Game transition fade out/in. */
    case 0x002BF803u: /* Frontend transition. */
    case 0x002BDA88u: /* Frontend transition backdrop blackout. */
    case 0x002DA4D0u: case 0x002DA715u: /* Menu canvas clear/tint. */
    case 0x0030A580u: /* MapMaker editor backdrop (sub_0030A550), under its
                         CENTRE scope (src/pc_mapmaker_widescreen.inc). */
        break;
    case 0x00155F8Eu: case 0x00156102u: /* Loading picture top/bottom borders. */
    case 0x0015682Du: /* Loading picture fade starts below its top border. */
        loading_band=1;break;
    default:return 0;
    }
    /* Only a complete authored canvas. Some frontend paths add one to the
       viewport's inclusive right/bottom, producing 641x481. A solid rectangle
       can also inherit a non-solid texture binding: AUTO then squeezes its
       six-vertex triangle list despite its full-screen bounds. Tag the known
       canvas passes explicitly. Loading bands span the same canvas width but
       retain their authored vertical bounds, alpha and timing. Their borders
       and fade together cover the display; panels/player views stay fitted. */
    if(!pc_display_wide_now() || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480) ||
       WORD_AT(frame+4u)!=0 ||
       (WORD_AT(frame+12u)!=640 &&
          !(WORD_AT(view+4u)==640 && WORD_AT(frame+12u)==641)))return 0;
    uint32_t top=WORD_AT(frame+8u),bottom=WORD_AT(frame+16u);
    if(loading_band) {
        if(top>=bottom || bottom>480 ||
           (caller==0x00155F8Eu ? top!=0 : bottom!=480))return 0;
    } else if(top!=0 || (bottom!=480 &&
              !(WORD_AT(view+0x18u)==480 && bottom==481)))return 0;
    int old=ui_placement;uint32_t old_tag=ui_tag;
    ui_place(1,caller);
    original();
    ui_place(old,old_tag);
    return 1;
}

/* sub_000F90D0 is the shared white wash used by gameplay flashes. It emits
 * a viewport-sized textured quad via sub_0001FB40, independently of the solid
 * fade helper above. Keep its colour, UVs, blend mode and intensity unchanged;
 * only the completed draw group must escape proportional HUD placement. */
void pc_display_flash_overlay(void (*original)(void))
{
    uint32_t view=WORD_AT(0x007E71C8u);
    if(!pc_display_wide_now() || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480)) {
        original();return;
    }
    int old=ui_placement;uint32_t old_tag=ui_tag;
    ui_place(1,0x000F90D0u);
    original();
    ui_place(old,old_tag);
}

/* Frontend and Objectives bars mix a black rectangle, two half-width decorative
 * strips and proportional labels. Only its background primitives stretch.
 * Exact US call sites exclude other uses of these common drawing helpers. */
void pc_display_footer_background(void (*original)(void))
{
    uint32_t caller=WORD_AT(g_esp),view=WORD_AT(0x007E71C8u);
    int old=ui_placement;
    uint32_t old_tag=ui_tag;
    int objectives=caller==0x002F3AEDu || caller==0x002F3B0Fu ||
        caller==0x002F3B48u || caller==0x002F3B77u ||
        caller==0x002F3BA9u || caller==0x002F3BDCu;
    if((!objectives && caller!=0x002D90EBu && caller!=0x002D911Bu && caller!=0x002D9148u) ||
       (!objectives && WORD_AT(0x0079094Cu)<=100) ||
       (objectives && guest_call(sub_001CDAE0,0)!=1) || !pc_display_wide_now() ||
       pc_display_hud_scale()>=1.f || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480)) {
        original();return;
    }
    ui_place(1,caller); /* STRETCH: full width, unchanged vertical geometry. */
    original();
    ui_place(old,old_tag); /* Flush before restoring the labels' placement. */
}

extern void sub_0001C5D0(void);
/* US title reveal: sub_002BDA00 surrounds the logo with four black 3D
 * quads. Hor+ exposes the outer edges of the left/right pair. Widen only
 * their two outer vertices about the camera centre; inner edges still meet
 * the unchanged logo, and its wipe, depth, colours and timing stay intact.
 * These are vertex writes inside an open primitive: do not flush or change
 * renderer placement here. Restore the caller's stack after emission. */
void pc_display_title_matte(void (*original)(void))
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),view=WORD_AT(0x007E71C8u);
    float scale=pc_display_hud_scale();
    if((caller!=0x002BDDB4u && caller!=0x002BDE0Au) ||
       (int32_t)WORD_AT(0x0079094Cu)<=100 || !pc_display_wide_now() ||
       !(scale>0.f && scale<1.f) || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480)) {
        original();return;
    }
    uint32_t saved[2]={WORD_AT(frame+4u),WORD_AT(frame+20u)};
    float outer[2];memcpy(outer,saved,sizeof outer);
    outer[0]/=scale;outer[1]/=scale;
    memcpy(&WORD_AT(frame+4u),&outer[0],4);
    memcpy(&WORD_AT(frame+20u),&outer[1],4);
    original();
    WORD_AT(frame+4u)=saved[0];WORD_AT(frame+20u)=saved[1];
}

void pc_display_menu_backdrop(void (*original)(void))
{
    /* Backdrop precedes the frontend's artwork and glyph batches. Present
       clears this host-only flag, so gameplay never inherits menu filtering. */
    pc_display_menu_filter_begin((int32_t)WORD_AT(0x0079094Cu)>100);
    const uint32_t projection=0x0055FA40u;
    uint32_t view=WORD_AT(0x007E71C8u),saved;
    float horizontal,scale=pc_display_hud_scale();
    /* Only the animated blue sheet in US sub_002DA440. The wireframe
       carousel, character previews and menu labels keep their own lens. */
    if(WORD_AT(g_esp)!=0x002DA51Bu || (int32_t)WORD_AT(0x0079094Cu)<=100 ||
       !pc_display_wide_now() || scale<=0.f || scale>=1.f ||
       !guest_writable(projection,64) || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480)) {
        original();return;
    }
    guest_call(sub_00022FF0,0);
    saved=WORD_AT(projection);memcpy(&horizontal,&saved,4);
    /* Undo Hor+ for this screen-filling artwork, retaining its animation.
       Use the guest projection setter so GPU constants and cached combined
       matrices agree, then restore it before any other draw can inherit it. */
    horizontal/=scale;memcpy(&WORD_AT(projection),&horizontal,4);
    guest_call(sub_0001C5D0,1,projection);
    original();
    guest_call(sub_00022FF0,0);
    WORD_AT(projection)=saved;
    guest_call(sub_0001C5D0,1,projection);
}

/* Scope actual glyph scale during main-menu construction/measurement and
 * row drawing. The spacing setter alone does not change the letters. */
extern void sub_0003F8D0(void);
#include "pc_settings_row_alignment.inc"
static RECOMP_TLS int video_font_depth;
/* The whole menu painter also owns selected values, which are drawn outside
 * the label-row routine. Scale the complete owned menu once. */
void pc_display_video_menu_font(void (*original)(void))
{
    if(!(video_font_menu(WORD_AT(g_esp+4u)) || controls_font_menu(WORD_AT(g_esp+4u)) || audio_font_menu(WORD_AT(g_esp+4u))) || video_font_depth) {original();return;}
    uint32_t saved_x=WORD_AT(0x007E7270u),saved_y=WORD_AT(0x007E7280u);
    float x,y;memcpy(&x,&saved_x,4);memcpy(&y,&saved_y,4);
    x*=.65f;y*=.65f;guest_call(sub_00022FF0,0);
    memcpy(&WORD_AT(0x007E7270u),&x,4);memcpy(&WORD_AT(0x007E7280u),&y,4);
    guest_call(sub_0003F8D0,0);
    int previous_filter=pc_display_menu_font_filter(1);video_font_depth++;
    SettingsRowPaint rows;settings_rows_begin(&rows,WORD_AT(g_esp+4));
    original();settings_rows_end(&rows);
    guest_call(sub_00022FF0,0);video_font_depth--;
    pc_display_menu_font_filter(previous_filter);
    WORD_AT(0x007E7270u)=saved_x;WORD_AT(0x007E7280u)=saved_y;
    guest_call(sub_0003F8D0,0);
}
void pc_display_main_menu_font(void (*original)(void),int building)
{
    /* One menu label can invoke several wrapping and drawing passes. Keep
       their read spans together, then discard them before menu input/ticks. */
    pc_prompts_layout_begin();
    uint32_t menu=WORD_AT(g_esp+4u),item=WORD_AT(g_esp+8u);
    int own_video=video_font_menu(menu) || controls_font_menu(menu) || audio_font_menu(menu);
    if(own_video && video_font_depth) {
        settings_row_center(menu,item,WORD_AT(g_esp+12));
        original();pc_prompts_layout_end();return;
    }
    int paused_video=(int32_t)WORD_AT(0x0079094Cu)<=100 && own_video;
    if((int32_t)WORD_AT(0x0079094Cu)<=100 && !paused_video) {original();pc_prompts_layout_end();return;}
    if(!building) {
        if(!guest_writable(menu,0x23c) || !guest_writable(item,0x8c) ||
           (!own_video && WORD_AT(item)!=7) || WORD_AT(item+0x88u)!=menu) {original();pc_prompts_layout_end();return;}
        uint32_t descriptor=WORD_AT(menu+4u);
        if(!own_video && (!guest_writable(descriptor,4) || WORD_AT(descriptor)!=0x002D0BE0u)) {
            original();pc_prompts_layout_end();return;
        }
    }
    uint32_t saved_x=WORD_AT(0x007E7270u),saved_y=WORD_AT(0x007E7280u);
    float x,y;memcpy(&x,&saved_x,4);memcpy(&y,&saved_y,4);
    guest_call(sub_00022FF0,0);
    float scale=own_video?.65f:.75f;
    x*=scale;y*=scale;
    memcpy(&WORD_AT(0x007E7270u),&x,4);memcpy(&WORD_AT(0x007E7280u),&y,4);
    guest_call(sub_0003F8D0,0);
    int previous_font_filter=pc_display_menu_font_filter(!building);
    original();
    pc_prompts_layout_end();
    guest_call(sub_00022FF0,0);
    pc_display_menu_font_filter(previous_font_filter);
    WORD_AT(0x007E7270u)=saved_x;WORD_AT(0x007E7280u)=saved_y;
    guest_call(sub_0003F8D0,0);
}

/* Only the circular weapon scope's four outer masks. Its textured aperture
 * and reticle retain the existing proportional placement. */
int pc_display_scope_mask(void (*original)(void))
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),view=WORD_AT(0x007E71C8u);
    /* The futuristic scope darkens through destination alpha, then adds its
       textured ring. Expand that full-view composite, not the ring artwork. */
    if(caller==0x00136856u && ui_tag==0x001364A0u && ui_placement==2) {
        uint32_t old_tag=ui_tag;int old=ui_placement;
        ui_place(1,caller);
        original();
        ui_place(old,old_tag);
        return 1;
    }
    unsigned side;
    switch(caller) {
    case 0x00136014u:side=0;break;
    case 0x00136032u:side=1;break;
    case 0x0013604Du:side=2;break;
    case 0x0013606Eu:side=3;break;
    default:return 0;
    }
    float ratio=pc_display_hud_scale();
    if(!pc_display_wide_now() || !(ratio>0.f) || ratio==1.f ||
       guest_call(sub_001CDAE0,0)!=1 || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480))return 0;
    int32_t rect[4];uint32_t saved[4],old_tag=ui_tag;int old=ui_placement;
    for(unsigned i=0;i<4;i++){saved[i]=WORD_AT(frame+4+i*4);rect[i]=(int32_t)saved[i];}
    pc_ui_scope_mask(rect,side,ratio);
    ui_place(1,caller);
    for(unsigned i=0;i<4;i++)WORD_AT(frame+4+i*4)=(uint32_t)rect[i];
    original();
    ui_place(old,old_tag);
    for(unsigned i=0;i<4;i++)WORD_AT(frame+4+i*4)=saved[i];
    return 1;
}

extern void sub_0001EFB0(void),sub_00019650(void),sub_00019D70(void);
static void scope_outer_fill(float ratio,uint32_t colour)
{
    float sx=pc_ui_scale_x(ratio),sy=pc_ui_scale_y(ratio);
    if(sx<1.f) {
        unsigned edge=(unsigned)ceilf(320.f*(1.f-sx));
        guest_call(sub_0001EFB0,5,0u,0u,edge,480u,colour);
        guest_call(sub_0001EFB0,5,640u-edge,0u,640u,480u,colour);
    }
    if(sy<1.f) {
        unsigned edge=(unsigned)ceilf(240.f*(1.f-sy));
        guest_call(sub_0001EFB0,5,0u,0u,640u,edge,colour);
        guest_call(sub_0001EFB0,5,0u,480u-edge,640u,480u,colour);
    }
}

/* Fill the extra host canvas even when the guest omits an exterior draw.
 * Conventional scopes are opaque. The futuristic scope instead builds a
 * destination-alpha mask (mode 14), composites the world through it (mode 6),
 * and adds its artwork. Extend that same translucent mask before its draws. */
void pc_display_scope(void (*original)(void),uint32_t tag)
{
    uint32_t view=WORD_AT(0x007E71C8u),old_tag=ui_tag;int old=ui_placement;
    float ratio=pc_display_hud_scale();
    if(!pc_display_wide_now() || !(ratio>0.f) || ratio==1.f ||
       guest_call(sub_001CDAE0,0)!=1 || !guest_writable(view,0x24) ||
       WORD_AT(view)!=0 || (WORD_AT(view+4u)!=639 && WORD_AT(view+4u)!=640) ||
       WORD_AT(view+0x14u)!=0 || (WORD_AT(view+0x18u)!=479 && WORD_AT(view+0x18u)!=480)) {
        original();return;
    }
    int translucent=tag==0x001364A0u;
    if(!translucent) {ui_place(2,tag);original();}
    ui_place(1,tag);
    uint32_t blend=guest_call(sub_00019650,1,0u);
    uint32_t mode=guest_call(sub_00019D70,1,translucent?14u:1u);
    scope_outer_fill(ratio,translucent?0x40u:0x7Fu);
    ui_place(translucent?2:old,translucent?tag:old_tag);
    guest_call(sub_00019650,1,blend);
    guest_call(sub_00019D70,1,mode);
    if(translucent) {
        original();
        ui_place(old,old_tag);
    }
}

/* Reticle positions are projected aim points: keep their screen location while
 * fitting only their local geometry. Fitting about the screen centre instead
 * would move a displaced reticle away from its target on a wide display.
 * The exact US call sites cover the shared weapon, alternate and turret
 * reticles plus every weapon using the common rotating zoom indicator. */
static int aim_full_view(void)
{
    uint32_t view=WORD_AT(0x007E71C8u);
    return (pc_display_wide_now() || pc_display_crosshair_size()!=100) && pc_display_hud_scale()>0.f &&
        guest_call(sub_001CDAE0,0)==1 && guest_writable(view,0x24) &&
        WORD_AT(view)==0 && (WORD_AT(view+4u)==639 || WORD_AT(view+4u)==640) &&
        WORD_AT(view+0x14u)==0 && (WORD_AT(view+0x18u)==479 || WORD_AT(view+0x18u)==480);
}
/* The outlined name is projected with the skull, not an ordinary HUD label.
 * Start a fresh renderer anchor for every actor; all outline/text passes share
 * it. The viewport and scissor fit around the label on both axes. */
void pc_display_actor_name(void (*original)(void))
{
    if(WORD_AT(g_esp)!=0x0013CE13u || !pc_display_wide_now() || !aim_full_view()) {
        original();return;
    }
    int old=ui_placement;uint32_t old_tag=ui_tag;
    ui_place(2,0x0013CE13u);original();ui_place(old,old_tag);
}
void pc_display_aim_primitive(void (*original)(void),unsigned kind)
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),offset=4,points=2;
    /* US sub_00017810 draws world-light coronas in projected screen pixels.
     * Close lights can extend far beyond the viewport; they are not HUD art.
     * Preserve both coloured and neutral glow layers, including their size,
     * UVs and alpha. Flush each layer before restoring the enclosing scope. */
    if(kind==0 && (caller==0x00017941u || caller==0x000179BCu) && aim_full_view()) {
        int old=ui_placement;uint32_t old_tag=ui_tag;
        ui_place(1,caller);original();ui_place(old,old_tag);return;
    }
    int anchor=1,matched=0,actor_icon=0;
    if(kind==2) menu_character_quad();
    if(kind==0) {
        matched=caller==0x0014CC10u || caller==0x001481E9u ||
            caller==0x001482F7u || caller==0x00136FFCu;
    } else if(kind==1) {
        matched=caller==0x00135F1Eu;offset=8;points=4;
    } else if(kind==2) {
        switch(caller) {
        case 0x00135BB4u:case 0x00135C5Au:case 0x00135CA7u:anchor=3;matched=1;break;
        case 0x00135CF6u:case 0x00135D58u:case 0x00135D95u:anchor=4;matched=1;break;
        /* sub_0013C560 emits two mirrored skull halves. Each rectangle's
           third argument meets the name (or the other half with no name);
           the right half's X bounds are reversed to mirror its texture. */
        case 0x0013CF7Au:case 0x0013D04Eu:actor_icon=1;matched=1;break;
        }
    }
    if(matched && !pc_developer_hud_visible()){g_esp+=4u;return;}
    if(!matched || (actor_icon && !pc_display_wide_now()) || !aim_full_view()){original();return;}
    uint32_t saved[8],old_tag=ui_tag;int old=ui_placement;
    float xy[8];
    for(unsigned i=0;i<points*2;i++)saved[i]=WORD_AT(frame+offset+i*4);
    memcpy(xy,saved,points*2*sizeof(float));
    if(kind!=2 || actor_icon) {
        if(actor_icon) {
            /* US13C560 local+28 is the measured name width. At either
             * rectangle call: 48 argument bytes + texture argument + return. */
            float name_width;uint32_t bits=WORD_AT(frame+0x60u);
            memcpy(&name_width,&bits,4);
            pc_ui_actor_icon_shape(xy,pc_display_hud_scale(),name_width,caller==0x0013D04Eu);
        }
        else pc_ui_aim_shape(xy,points,pc_display_hud_scale());
        if(!actor_icon)pc_ui_aim_size(xy,points,pc_display_crosshair_size()*.01f);
        for(unsigned i=0;i<points*2;i++)memcpy(&WORD_AT(frame+offset+i*4),&xy[i],4);
    }
    ui_place(anchor,caller);original();ui_place(old,old_tag);
    for(unsigned i=0;i<points*2;i++)WORD_AT(frame+offset+i*4)=saved[i];
}
void pc_display_aim_panel(void (*original)(void),uint32_t tag)
{
    if(!pc_developer_hud_visible()){g_esp+=4u;return;}
    if(!aim_full_view()){original();return;}
    uint32_t old_tag=ui_tag;int old=ui_placement;
    ui_place(1,tag);original();ui_place(old,old_tag);
}

/* Special scope: keep the ring/border art fitted. Its gradient rectangles
 * extend to the output edges and its framebuffer composite spans the screen. */
void pc_display_effect_scope(void (*original)(void))
{
    if(!aim_full_view()){original();return;}
    uint32_t old_tag=ui_tag;int old=ui_placement;
    ui_place(2,0x00137F00u);original();ui_place(old,old_tag);
}

/* US primitive ABIs: 0 = integer textured rectangle; 1 = four pointers
 * to XYZ vertices (after width, height, colour); 2 = float gradient rectangle.
 * ESI still holds the lock-on target record at these exact call sites. Using
 * that shared centre keeps the two box halves and orbiting pieces together. */
void pc_display_weapon_effect(void (*original)(void),unsigned kind)
{
    uint32_t frame=g_esp,caller=WORD_AT(frame),addresses[8],saved[8];
    unsigned points=2;int lock=0,gradient=0,composite=0;
    if(kind==0 && pause_glass_depth && caller==0x002F3592u) {
        int old=ui_placement;uint32_t old_tag=ui_tag;
        ui_place(1,caller);original();ui_place(old,old_tag);return;
    }
    if(kind==0 && viewfinder_primitive(original))return;
    if(kind==0) {
        lock=caller==0x0013871Bu || caller==0x0013874Au;
        /* Ghost Gun living-actor reveal (US sub_00122F10): this rectangle
         * composites a filtered screen copy over the actor's projected bounds.
         * Its coordinates already match the world camera, so centering it as
         * a 4:3 HUD element detaches the image from Past Cortez in widescreen.
         * Only the final composite changes placement; keep its UVs, tint and
         * the preceding 256x256 blur passes exactly as the guest authored them. */
        composite=(caller==0x00138471u && ui_tag==0x00137F00u) ||
                  caller==0x001232A9u;
    } else if(kind==1) {
        points=4;
        lock=caller==0x00138A6Cu || caller==0x00138C5Cu ||
            caller==0x00138D73u || caller==0x00138F1Du;
    } else if(kind==2 && ui_tag==0x00137F00u) {
        switch(caller) {
        case 0x00138227u:case 0x0013825Au:case 0x00138285u:case 0x001382B1u:
        case 0x001382DDu:case 0x00138309u:case 0x00138339u:case 0x0013836Cu:
            gradient=1;break;
        }
    }
    if((!lock && !gradient && !composite) || !aim_full_view()){original();return;}
    float cx=320.f,cy=240.f,xy[8],ratio=pc_display_hud_scale();
    if(lock) {
        if(!guest_writable(g_esi,8)){original();return;}
        memcpy(&cx,&WORD_AT(g_esi),4);memcpy(&cy,&WORD_AT(g_esi+4),4);
        if(!isfinite(cx) || !isfinite(cy)){original();return;}
    }
    if(!composite) {
        for(unsigned i=0;i<points;i++) {
            uint32_t address=kind==1?WORD_AT(frame+16+i*4):frame+4+i*8;
            if(kind==1 && !guest_writable(address,12)){original();return;}
            for(unsigned axis=0;axis<2;axis++) {
                unsigned n=i*2+axis;addresses[n]=address+axis*4;
                saved[n]=WORD_AT(addresses[n]);
                if(kind==0)xy[n]=(float)(int32_t)saved[n];else memcpy(&xy[n],&saved[n],4);
                if(!isfinite(xy[n])){original();return;}
                float centre=axis?cy:cx,scale=axis?pc_ui_scale_y(ratio):pc_ui_scale_x(ratio);
                float extent=axis?480.f:640.f;
                if(gradient && xy[n]<=1.f)xy[n]=0.f;
                else if(gradient && xy[n]>=extent-1.f)xy[n]=extent;
                else xy[n]=centre+(xy[n]-centre)*scale;
                /* Reject invalid target/vertex data before modifying anything. */
                if(!isfinite(xy[n]) || xy[n]<-1000000.f || xy[n]>1000000.f){original();return;}
            }
        }
        /* Save every vertex first: pointer arguments may alias. */
        for(unsigned i=0;i<points*2;i++) {
            if(kind==0)WORD_AT(addresses[i])=(uint32_t)(int32_t)roundf(xy[i]);
            else memcpy(&WORD_AT(addresses[i]),&xy[i],4);
        }
    }
    uint32_t old_tag=ui_tag;int old=ui_placement;
    ui_place(1,caller);original();ui_place(old,old_tag);
    if(!composite)for(unsigned i=0;i<points*2;i++)WORD_AT(addresses[i])=saved[i];
}
