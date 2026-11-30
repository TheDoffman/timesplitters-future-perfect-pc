#include <stddef.h>
/* US Xbox build 45410066. Insert through the title's own button builder:
   Settings sub_002CBFC0, and paused Options sub_002F5520. Original controls,
   audio/video, layout, highlighting and navigation stay in the guest engine. */
#include "pc_display_menu.h"
#include "pc_settings.h"
#include "pc_controls.h"
#include "pc_developer.h"
#include "pc_debug.h"
#include "graphics/graphics_settings.h"
#include "graphics/pc_vsync_settings.h"
#define KB_OPEN 0x1200fu
#define PAUSE_SETTINGS_OPEN 0x12018u
#define PAUSE_SETTINGS_BUILD 0x12019u
#define PAUSE_SETTINGS_BACK 0x1201bu
static uint32_t pause_settings_caption(void);
static uint32_t kb_caption(void);
static uint32_t controls_caption(void);
static int controls_native_button(void (*original)(void));
static int controls_font_menu(uint32_t menu);
static int controls_tabs_visible(void);
static void settings_tabs_footer(uint32_t menu);
static void main_update_notice_open(uint32_t menu);
static void main_update_notice_draw(uint32_t menu);
static unsigned online_opening_frames;
static int online_opening_pending;
static void online_opening_draw(uint32_t menu);
static void online_opening_tick(void);
static void native_multiplayer_tick(void);
static void native_multiplayer_refresh_click(uint32_t menu);
static void native_multiplayer_open(uint32_t source);
static const char *native_multiplayer_notice(uint32_t menu);
static unsigned story_browser_preview(unsigned mission);
static int native_multiplayer_lobby_notice(uint32_t menu);
static int native_multiplayer_browser_notice(uint32_t menu);
static int native_multiplayer_notice_bounds(uint32_t menu,float x,float y,float w,float h);
#ifdef _WIN32
static void native_multiplayer_story_open(uint32_t menu);
static void story_rewards_profiles_capture(void);
#endif
static void (*native_multiplayer_lookup(uint32_t address))(void);
static void settings_tabs_footer_style(uint32_t menu,uint32_t sx,uint32_t sy,uint32_t colour);
static int controls_tabs_poll(uint32_t menu);
static void controls_tabs_flush(void);
static int audio_font_menu(uint32_t menu);
static int audio_tabs_poll(uint32_t menu);
static void audio_tabs_flush(void);
#include "pc_display_memory.h"
#include "pc_prompts.h"
#include "pc_network.h"
#ifdef TSFP_PC_DISCORD
#include "pc_discord_guest.h"
#include "pc_breadcrumbs.h"
#include "pc_guest_memory.h"
#endif
#include "pc_display.h"
#include "pc_runtime_settings.h"
int pc_display_save_fullscreen(int enabled)
{ return pc_runtime_bool_save("fullscreen",enabled); }
#include "pc_native_rate.h"
#include "pc_frame_rate_settings.h"
#include "pc_audio_settings.h"
#include "graphics/post_aa_settings.h"
#include "texture_mode.h"
#include "pc_cutscene.h"
#ifndef _WIN32
#include "platform/win32_compat.h"
/* Win32 protection values not produced by the POSIX mapper. */
#define PAGE_GUARD 0x100
#define PAGE_EXECUTE_WRITECOPY 0x80
#endif
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
#include "pc_online.h"
#endif
#include <stdarg.h>
#include <stdlib.h>

#include "recomp_types.h"
#include <stdio.h>
#include <string.h>

extern uint32_t xbox_HeapAlloc(uint32_t bytes, uint32_t alignment);
#define WORD_AT(a) (*(uint32_t *)((uintptr_t)(uint32_t)(a) + g_xbox_mem_offset))
static int pc_story_menu_button(void (*original)(void));
static int multiplayer_exit_button(void (*original)(void));
static void multiplayer_profiles_capture(void);
#ifdef _WIN32
static int pc_story_lobby_button(void (*original)(void));
static int story_result_button(void (*original)(void));
#endif

typedef struct GuestRegisters {
    uint32_t a,c,d,sp,b,si,di,bp,seh;
    RecompXmm xmm[8];
    double fp[8];
    int fp_top,fp_cmp,df;
    uint16_t fp_cc,fp_control;
#ifdef RECOMP_STATUS_FLAGS_SUPPORTED
    tsfp_status_flags status;
#endif
} GuestRegisters;

static void save_registers(GuestRegisters *r)
{
#ifdef RECOMP_STATUS_FLAGS_SUPPORTED
    r->status=g_status_flags;
#endif
    r->a=g_eax; r->c=g_ecx; r->d=g_edx; r->sp=g_esp;
    r->b=g_ebx; r->si=g_esi; r->di=g_edi; r->bp=g_ebp; r->seh=g_seh_ebp;
    r->xmm[0]=g_xmm0; r->xmm[1]=g_xmm1; r->xmm[2]=g_xmm2; r->xmm[3]=g_xmm3;
    r->xmm[4]=g_xmm4; r->xmm[5]=g_xmm5; r->xmm[6]=g_xmm6; r->xmm[7]=g_xmm7;
    memcpy(r->fp,g_fp_stack,sizeof r->fp);
    r->fp_top=g_fp_top; r->fp_cmp=g_fp_cmp; r->df=g_df;
    r->fp_cc=g_fp_cc; r->fp_control=g_fp_control_word;
}

static void restore_registers(const GuestRegisters *r)
{
#ifdef RECOMP_STATUS_FLAGS_SUPPORTED
    g_status_flags=r->status;
#endif
    g_eax=r->a; g_ecx=r->c; g_edx=r->d; g_esp=r->sp;
    g_ebx=r->b; g_esi=r->si; g_edi=r->di; g_ebp=r->bp; g_seh_ebp=r->seh;
    g_xmm0=r->xmm[0]; g_xmm1=r->xmm[1]; g_xmm2=r->xmm[2]; g_xmm3=r->xmm[3];
    g_xmm4=r->xmm[4]; g_xmm5=r->xmm[5]; g_xmm6=r->xmm[6]; g_xmm7=r->xmm[7];
    memcpy(g_fp_stack,r->fp,sizeof r->fp);
    g_fp_top=r->fp_top; g_fp_cmp=r->fp_cmp; g_df=r->df;
    g_fp_cc=r->fp_cc; g_fp_control_word=r->fp_control;
}

static void push(uint32_t word)
{ g_esp-=4; WORD_AT(g_esp)=word; }

static int guest_writable(uint32_t address,size_t bytes)
{
    /* Every caller supplies a known extent. Query it afresh: these checks may
     * occur on either side of guest callbacks and cannot share VM snapshots. */
    PcGuestRegion region={0,0,0};
    return pc_display_writable(&region,g_xbox_mem_offset,address,bytes);
}

#include "graphics/visibility_guest.inc"

/* Context +0 is the global/network slot; +4 is local ownership (-1 remote). */
static unsigned controls_context_port(uint32_t player)
{
    if(!guest_writable(player,8))return 4;
    unsigned local=WORD_AT(player+4);
    if(local>=4)return 4;
    unsigned port=WORD_AT(0x6b93c0+local*4);return port<4?port:4;
}

/* Saved port preferences do not claim a controller until a local player joins.
 * Gameplay (including pause) owns context+4/6B93C0; frontend join panels own
 * 74E914 and state1 means still waiting for Start. Unknown counts stay reserved. */
static unsigned controls_active_ports(void)
{
    unsigned count=WORD_AT(0x5236c4),ports=1u;
    if(count>4)return 15u;
    if(count<=1)return ports;
    unsigned players=WORD_AT(0x790950),base=WORD_AT(0x7b0c48);
    if((int32_t)WORD_AT(0x79094c)<=100 && players>0 && players<=4 &&
       guest_writable(base,players*0x1584u)) {
        for(unsigned i=0;i<players;i++) {
            unsigned port=controls_context_port(base+i*0x1584u);
            if(port<4)ports|=1u<<port;
        }
        return ports;
    }
    for(unsigned i=0;i<count;i++)if(WORD_AT(0x74f9ec+i*4)!=1u) {
        unsigned port=WORD_AT(0x74e914+i*4);if(port<4)ports|=1u<<port;
    }
    return ports;
}

static float cutscene_camera_zoom(void)
{
    PcDisplayMode mode = pc_display_effective();
    uint32_t viewport = WORD_AT(0x007E71C8u);
    int height, full, animated;
    if (WORD_AT(0x007DE458u) & 0x20000000u) {
        /* sub_001CEBC0's story renderer calls sub_0006F150; its special
         * 9/16 mode omits the matte (sub_0003C420). */
        if (WORD_AT(0x004C045Cu)==9 && WORD_AT(0x004C0458u)==16) return 1.f;
        height = (int32_t)WORD_AT(0x004E8CF4u);
        full = animated = (int)(height * .145f);
    } else {
        float phase;
        uint32_t bits = WORD_AT(0x007490ECu);
        memcpy(&phase,&bits,sizeof phase);
        if (WORD_AT(0x007490E8u) || !(phase>0 && phase<=1) ||
            !guest_writable(viewport,0x1C)) return 1.f;
        height = (int32_t)WORD_AT(viewport+0x18u) -
                 (int32_t)WORD_AT(viewport+0x14u) + 1;
        full = 71;
        animated = (int)(70 * phase) + 1;
    }
    return pc_cutscene_camera_zoom(mode.width,mode.height,height,full,animated);
}

static float gameplay_fov_scale(uint32_t caller)
{
    uint32_t actor=WORD_AT(0x007B0C7Cu), phase_bits=WORD_AT(0x007490ECu);
    float phase;
    memcpy(&phase,&phase_bits,4);
    /* Only the two player-camera projections in sub_000CCAB0. Story camera
       sub_000C95E0, terminal views and scripted letterbox transitions retain
       their authored lens. Do not rewrite gameplay/weapon zoom state. */
    /* Frontend scenes reuse a player camera and state 2. Match the signed
       scene > 100 test in US sub_001CE9A0 to retain their authored lens. */
    if((int32_t)WORD_AT(0x0079094Cu)>100 ||
       (caller!=0x000CCBEDu && caller!=0x000CDD35u) ||
       (WORD_AT(0x007DE458u)&0x20000000u) ||
       (!WORD_AT(0x007490E8u) && phase>0.f) ||
       !guest_writable(actor,0x118) ||
       (WORD_AT(actor+0x114)!=2 && WORD_AT(actor+0x114)!=4 &&
        WORD_AT(actor+0x114)!=0x800) ||
       WORD_AT(actor+8)!=WORD_AT(0x007B0CC0u)) return 1.f;
    /* US sub_00258F50 enters state 4 when ground contact is lost; the
       landing path returns to state 2. US sub_00225C70 enters state 0x800
       inside Zeppelin air lifts and returns to 4 on exit. All three states
       retain the player's own lens, including weapon zoom. */
    return pc_display_fov_scale();
}

#ifdef TSFP_PC_DISCORD
static int discord_guest_read(void *context,uint32_t address,void *out,size_t bytes)
{
    uintptr_t host=(uintptr_t)address+g_xbox_mem_offset;
    /* Each decoder read has a known extent. Validate it afresh without walking
     * the end of the whole guest mapping for every string byte. */
    PcGuestRegion region={0,0,0};
    (void)context;
    if(!address || bytes>UINT32_MAX-address ||
       !pc_guest_memory_in_span(&region,host,bytes,0)) return 0;
    memcpy(out,(const void *)host,bytes);return 1;
}
#endif

static void video_sidebar_tick(void);
void pc_display_camera(void (*original)(void))
{
    pc_settings_active_ports_reader(controls_active_ports);
    pc_developer_video_register(video_sidebar_tick);
#ifdef TSFP_PC_DISCORD
    /* Sample guest RAM on its own thread; publish only plain values to IPC. */
    static ULONGLONG discord_sampled;
    static PcDiscordGuestCache discord_cache;
    ULONGLONG now=GetTickCount64();
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    static ULONGLONG network_frame,network_frame_gap;
    if(network_frame && now>=network_frame && now-network_frame>network_frame_gap)network_frame_gap=now-network_frame;
    network_frame=now;
#endif
    if(now-discord_sampled>=1000) {
        PcDiscordSnapshot sample;
        int network=0;
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
        double latency;unsigned peers;
        network=pc_network_latency(&latency,&peers);
        static ULONGLONG network_sampled;
        if(!network)network_frame_gap=0;
        if(network && (!network_sampled || now-network_sampled>=10000)) {
            int32_t values[PC_NETWORK_SYNC_FIELDS];
            if(pc_network_sync_snapshot(values)) {
                values[14]=latency<0.?-1:(latency>2147483647.?INT32_MAX:(int32_t)latency);
                values[15]=network_frame_gap>INT32_MAX?INT32_MAX:(int32_t)network_frame_gap;
                pc_capture_network(values);network_sampled=now;network_frame_gap=0;
            }
        }

#endif
        pc_discord_sample(&sample,discord_guest_read,NULL,&discord_cache,network);
        pc_capture_gameplay(sample.scene,sample.mode,sample.menu_mode,sample.paused,sample.network,(sample.flags&0x20000000u)!=0);
        pc_capture_match(sample.humans,sample.bots,sample.difficulty,sample.capacity);
        pc_discord_submit(&sample);discord_sampled=now;
    }
#endif
    static float last_factor;
    uint32_t player, matrix;
    float factor, zoom, fov_scale=gameplay_fov_scale(WORD_AT(g_esp));
    original();
    PcGuestRegion region={0,0,0};
    /* US build sub_000C77C0 creates the player's perspective matrix through
       sub_00151CF0, then writes tan(vertical FOV/2) at +0x37c and the
       horizontal frustum extent at +0x380. Widen both projection and CPU
       culling together, after the original's cutscene aspect clamp. */
    player=WORD_AT(0x007B0CC0u);
    /* Camera allocations use the Xbox 0x80000000 RAM alias, not low VAs. */
    if(!pc_display_writable(&region,g_xbox_mem_offset,player,0x384)) return;
    matrix=WORD_AT(player+0x204u);
    if(!pc_display_writable(&region,g_xbox_mem_offset,matrix,64)) return;
    float *projection=(float *)((uintptr_t)matrix+g_xbox_mem_offset);
    factor=pc_mapmaker_canvas_camera_factor(pc_display_camera_factor(),
        projection[0]!=0.f?projection[5]/projection[0]:0.f);
    zoom=cutscene_camera_zoom();
    if(factor!=last_factor) {
        last_factor=factor;
        fprintf(stderr,"[PC-DISPLAY] Camera horizontal factor %.6f; projection and CPU frustum\n",factor);
    }
    if(factor!=1.f || zoom!=1.f || fov_scale!=1.f) {
        float *horizontal=(float *)((uintptr_t)(player+0x380u)+g_xbox_mem_offset);
        float *vertical=(float *)((uintptr_t)(player+0x37cu)+g_xbox_mem_offset);
        /* Fit the cinematic aperture; ultrawide crops vertically to fill.
         * Widening past that aperture exposes authored backdrop edges.
         * Keep GPU projection and CPU culling in agreement on both axes. */
        projection[0]*=zoom/(factor*fov_scale);
        projection[5]*=zoom/fov_scale;
        *horizontal*=factor*fov_scale/zoom;
        *vertical*=fov_scale/zoom;
    }
    {
        /* One line per change of what drives this view (scene, player mode,
         * camera flags/viewport, factors), capped, so a playtest log shows
         * the aspect a mounted gun or MapMaker camera view actually got. */
        static uint32_t last_key[4];static unsigned logs;
        uint32_t actor=WORD_AT(0x007B0C7Cu),mode=0,viewport=WORD_AT(0x007E71C8u),vx=0,vy=0;
        float *projection=(float *)((uintptr_t)matrix+g_xbox_mem_offset);
        if(pc_display_writable(&region,g_xbox_mem_offset,actor,0x118)) mode=WORD_AT(actor+0x114u);
        if(pc_display_writable(&region,g_xbox_mem_offset,viewport,0x1C)) {
            vx=WORD_AT(viewport+4u)-WORD_AT(viewport);vy=WORD_AT(viewport+0x18u)-WORD_AT(viewport+0x14u);
        }
        uint32_t key[4]={WORD_AT(0x0079094Cu)^(mode<<8),WORD_AT(player+0x21Cu),vx<<16^vy,
                         (uint32_t)(factor*1000.f)^(uint32_t)(zoom*1000.f)<<12^(uint32_t)(fov_scale*1000.f)<<22};
        if(logs<48u && memcmp(key,last_key,sizeof key)) {
            memcpy(last_key,key,sizeof key);logs++;
            fprintf(stderr,"[PC-DISPLAY] View: scene %d, player mode 0x%X, camera flags 0x%08X, viewport %ux%u, "
                    "factor %.4f zoom %.4f fov %.4f, projection x/y %.4f/%.4f (aspect %.4f), fov %.1f\n",
                    (int32_t)WORD_AT(0x0079094Cu),(unsigned)mode,(unsigned)WORD_AT(player+0x21Cu),(unsigned)vx+1u,(unsigned)vy+1u,
                    factor,zoom,fov_scale,projection[0],projection[5],
                    projection[0]!=0.f?projection[5]/projection[0]:0.f,*(float *)((uintptr_t)(player+0x384u)+g_xbox_mem_offset));
        }
    }
}

void pc_display_perspective_projection(void (*original)(void))
{
    const uint32_t caller=WORD_AT(g_esp), destination=WORD_AT(g_esp+4);
    uint32_t camera, matrix;
    original();
    /* US 151CF0 unconditionally writes all 16 destination floats before
       returning, with no guest callbacks. Its successful return establishes
       this output's writable extent; do not query it again below. Camera
       sources still need a fresh, correction-local permission check. */
    PcGuestRegion region={0,0,0};
    /* US sub_001B73F0 builds the first-person weapon lens; sub_002C44D0
       rebuilds the character picker lens, including when models change.
       Neither goes through pc_display_camera. Correct each freshly built
       matrix, rather than copying the world camera's different FOV/zoom or
       adjusting a retained matrix repeatedly while a new character loads. */
    if(caller==0x001B7482u || caller==0x002C46EFu) {
        float *projection=(float *)((uintptr_t)destination+g_xbox_mem_offset);
        projection[0]/=pc_display_camera_factor();
        if(caller==0x001B7482u) {
            float aperture=pc_display_weapon_fov_scale();
            projection[0]/=aperture;projection[5]/=aperture;
        }
        return;
    }
    /* These two US decal passes rebuild a perspective matrix with biased
       near/far planes instead of using the camera projection. Match the
       active camera's aperture, including widescreen and cinematic zoom,
       while retaining the original depth bias. Other perspective builders
       include menus and offscreen effects and must keep their own aperture. */
    if(caller!=0x00112F7Fu && caller!=0x00115B0Cu) return;
    camera=WORD_AT(0x007B0CC0u);
    if(!pc_display_writable(&region,g_xbox_mem_offset,camera,0x208)) return;
    matrix=WORD_AT(camera+0x204u);
    if(!pc_display_writable(&region,g_xbox_mem_offset,matrix,64)) return;
    WORD_AT(destination)=WORD_AT(matrix);
    WORD_AT(destination+0x14u)=WORD_AT(matrix+0x14u);
}

static uint32_t audio_caption;
static uint32_t audio_options_caption(void)
{
    if(!audio_caption) {
        const char label[]="Audio Options";
        audio_caption=xbox_HeapAlloc(sizeof label,4);
        if(audio_caption)memcpy((void *)((uintptr_t)audio_caption+g_xbox_mem_offset),label,sizeof label);
    }
    return audio_caption;
}
static void sd_width(void);
static void sd_buttons(void (*original)(void));
static void sd_capacity(void (*original)(void));
static int audio_native_button(void (*original)(void));
static void developer_match_button(uint32_t callsite);
void pc_display_menu_button(void (*original)(void))
{
    static uint32_t caption;
    static unsigned reported;
    const uint32_t callsite=WORD_AT(g_esp), callback=WORD_AT(g_esp+20);
    const int frontend=callsite==0x002CC116u && callback==0x002CBE50u;
    const int paused=callsite==0x002F561Cu && callback==0x002EC1A0u;
    GuestRegisters r;
    if(controls_native_button(original) || audio_native_button(original))return;
    developer_match_button(callsite);
    pc_story_network_pause_style();
    if(pc_story_menu_button(original)) return;
    if(multiplayer_exit_button(original)) return;


    if(callsite==0x0019440bu)sd_width();
    if(callsite==0x001944c3u && callback==0x00192e60u){sd_buttons(original);return;}
    if(callsite==0x0019450au){sd_capacity(original);return;}
    if(paused) {
        uint32_t frame=g_esp,old_caption=WORD_AT(frame+4u),label=pause_settings_caption();
        if(label) {WORD_AT(frame+4u)=label;WORD_AT(frame+20u)=PAUSE_SETTINGS_OPEN;}
        original();WORD_AT(frame+4u)=old_caption;WORD_AT(frame+20u)=callback;return;
    }
    if(callsite==0x002F5666u && callback==0x002EC1F0u) {
        /* Keep the native record/setters, but omit the old Audio row from
         * layout/navigation. Its actions now live in Settings. */
        uint32_t frame=g_esp,flags=WORD_AT(frame+12u);
        WORD_AT(frame+12u)=flags|0x21u;original();WORD_AT(frame+12u)=flags;
        if(guest_writable(g_eax,0xb4u))WORD_AT(g_eax+0xb0u)=0;
        return;
    }
    if(callback==0x002CBE10u || callback==0x002EC1F0u) {
        uint32_t frame=g_esp,old_caption=WORD_AT(frame+4),label=audio_options_caption();
        uint32_t builder=WORD_AT(0x007BB1E0u),flags=0;
        int valid=callback==0x002CBE10u && guest_writable(builder,0x2c);
        if(label)WORD_AT(frame+4)=label;
        /* The frontend uses left-aligned rows. Pause Options instead inherits
         * its own centered/split-screen style, just like Controls and Video.
         * Renaming Audio must not replace that context-dependent layout. */
        if(valid) { flags=WORD_AT(builder+0x28);WORD_AT(builder+0x28)=0x26200u; }
        original();WORD_AT(frame+4)=old_caption;
        if(valid)WORD_AT(builder+0x28)=flags;
        return;
    }
    if(callsite==0x002C4042u) {
        /* Keep the native update/save record, but remove its visual row and
         * navigation target; Video Options now owns subtitle changes. */
        uint32_t frame=g_esp,flags=WORD_AT(frame+12);
        WORD_AT(frame+12)=flags|0x21u;original();WORD_AT(frame+12)=flags;return;
    }
#ifdef _WIN32
    if(story_result_button(original)) return;
    if(pc_story_lobby_button(original)) return;
#endif
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    if(callsite==0x002D0DAFu && WORD_AT(g_esp+8u)==3u) {
        static uint32_t multiplayer_caption;
        if(!multiplayer_caption) {
            const char label[]="Multiplayer";
            multiplayer_caption=xbox_HeapAlloc(sizeof label,4);
            if(multiplayer_caption)memcpy((void *)((uintptr_t)multiplayer_caption+g_xbox_mem_offset),label,sizeof label);
        }
        const uint32_t frame=g_esp,previous=WORD_AT(frame+4u);
        if(multiplayer_caption)WORD_AT(frame+4u)=multiplayer_caption;
        original();WORD_AT(frame+4u)=previous;return;
    }
    if(callsite==0x001CC0A3u && callback==0x001CC050u) {
        static uint32_t online_caption;
        const uint32_t frame=g_esp, previous_caption=WORD_AT(frame+4);
        /* Replace the original Xbox Live row in place. Its font, layout and
           position above System Link remain owned by the original builder. */
        if(!online_caption) {
            const char text[]="ONLINE";
            online_caption=xbox_HeapAlloc(sizeof text,4);
            if(online_caption) memcpy((void *)((uintptr_t)online_caption+g_xbox_mem_offset),text,sizeof text);
        }
        if(online_caption) {
            WORD_AT(frame+4)=online_caption;
            WORD_AT(frame+20)=0x1200du;
        }
        original();
        WORD_AT(frame+4)=previous_caption; WORD_AT(frame+20)=callback;
        return;
    }
#endif
    if(!frontend) { original();return; }
    save_registers(&r);
    if(!caption) {
        const char text[]="Video Options";
        caption=xbox_HeapAlloc(sizeof text,4);
        if(caption) memcpy((void *)((uintptr_t)caption+g_xbox_mem_offset),text,sizeof text);
    }
    if(caption) {
        /* Insert Video before Controls, using the same six-argument cdecl
           ABI. Restore the caller before building Controls so its arguments
           and return value still belong to the original row. */
        push(0); push(PC_DISPLAY_MENU_CALLBACK); push(0); push(0); push(UINT32_MAX); push(caption);
        push(callsite);
        original();
        if(!(reported & (paused?2u:1u))) {
            reported|=paused?2u:1u;
            fprintf(stderr,"[PC-DISPLAY-MENU] Video Options added to %s\n",paused?"paused Options":"main Settings");
        }
    }
    restore_registers(&r);
    uint32_t frame=g_esp,old_caption=WORD_AT(frame+4),label=controls_caption();
    if(label)WORD_AT(frame+4)=label;
    original();WORD_AT(frame+4)=old_caption;
}


/* All five callbacks occupy unused INT3 padding, inside the guest code guard.
   The original XBE remains unchanged. A menu descriptor is four guest VAs:
   construct, update, draw, destroy, as consumed by sub_00078E50. */
#define BUILD_CB 0x12009u
#define TICK_CB 0x1200au
#define SELECT_CB 0x1200bu
#define BACK_CB 0x1200cu
#define FOV_DRAW_CB 0x1200eu
extern void sub_00079B70(void), sub_00075B70(void), sub_00071B10(void);
extern void sub_00071C50(void), sub_00079D60_gen(void), sub_000771D0(void);
extern void sub_00078980(void), sub_000770E0(void);
extern void sub_000814B0(void), sub_00154FE0(void), sub_00074910(void);
extern void sub_0007D480(void), sub_000717D0(void), sub_00075430(void);
static uint32_t storage, parent_menu, previous_menu, current_menu;
static PcDisplayMode modes[PC_DISPLAY_MODE_CAPACITY], all_modes[PC_DISPLAY_MODE_CAPACITY], staged, previous;
static int all_mode_count, selected_aspect;
enum { DISPLAY_HOME, DISPLAY_CONFIRM, DISPLAY_GRAPHICS, DISPLAY_VIEW, DISPLAY_RESTART, DISPLAY_ADVANCED };
static int mode_count, selected_mode, page, staged_fov, previous_fov;
static int staged_weapon_fov=PC_FOV_DEFAULT,previous_weapon_fov=PC_FOV_DEFAULT,previous_weapon_percent=PC_WEAPON_FOV_DEFAULT;
static uint32_t weapon_fov_row,window_mode_row,vsync_row;
static int staged_vsync,applied_vsync;
static int staged_crosshair=100,previous_crosshair=100;
static int staged_fullscreen,previous_fullscreen;
static int apply_page=DISPLAY_HOME;
static int staged_rate, applied_rate;
static unsigned applied_texture;
static unsigned staged_aa,applied_aa;
static int staged_msaa=1,staged_supersampling;
static int staged_anisotropy=1,staged_ao,staged_cache=1;
static int restart_baseline_set,running_msaa=1,running_supersampling;
static uint32_t post_aa_row,renderer_row;
static int staged_renderer,applied_renderer,running_renderer;
static uint32_t apply_row;
static uint32_t rate_row,subtitle_row,feed_row,counter_row;
static uint32_t hud_row,watermark_row;
static PcViewSettings visibility_shown;
static unsigned staged_subtitles,applied_subtitles;
static uint32_t resolution_row, aspect_row;
static uint32_t texture_row;
static unsigned texture_choice;
static ULONGLONG deadline;
static char status[192];
/* Fixed backing storage survives transitions and renderer references. */
#define TEXT_BYTES 192
#define MODE_TEXT_BASE 32
#define VSYNC_TEXT_BASE (MODE_TEXT_BASE+PC_DISPLAY_MODE_CAPACITY+PC_DISPLAY_ASPECT_COUNT+4)
#define VISIBILITY_TEXT_BASE (VSYNC_TEXT_BASE+3)
#define RENDERER_TEXT_BASE (VISIBILITY_TEXT_BASE+2)
#define TEXT_ADDRESS(i) (storage+64u+(uint32_t)(i)*TEXT_BYTES)
static uint32_t text_at(int i,const char *format,...)
{
    va_list args;
    va_start(args,format);
    vsnprintf((char *)((uintptr_t)TEXT_ADDRESS(i)+g_xbox_mem_offset),TEXT_BYTES,format,args);
    va_end(args);
    return TEXT_ADDRESS(i);
}
static uint32_t guest_call(void (*fn)(void),unsigned count,...)
{
    GuestRegisters r;
    uint32_t args[12],result; unsigned i;
    va_list ap;
    save_registers(&r);
    va_start(ap,count); for(i=0;i<count;i++) args[i]=va_arg(ap,uint32_t); va_end(ap);
    for(i=count;i;i--) push(args[i-1]);
    push(PC_DISPLAY_MENU_CALLBACK); fn(); result=g_eax;
    restore_registers(&r);
    return result;
}
static void menu_video_click_sound(uint32_t menu,uint32_t item)
{
    /* Native choice Previous/Next uses sound-table slot +8 at US75651/75720.
     * Row clicks only move focus, so supply that same feedback for Video. */
    extern void sub_00021780(void);
    if(!storage || page==DISPLAY_CONFIRM || page==DISPLAY_RESTART || !guest_writable(menu,8) ||
       WORD_AT(menu+4)!=storage || !guest_writable(item,0x8c) ||
       WORD_AT(item+0x88)!=menu || (WORD_AT(item+0x28)&5u))return;
    unsigned id=WORD_AT(item+0x14);
    if(!(id<=2u || (id>=7u && id<=14u) || id==16u || id==17u || id==109u || (id>=100u && id<=105u)))return;
    uint32_t sounds=WORD_AT(0x007BA178u);
    if(WORD_AT(0x007BA16Cu) && guest_writable(sounds,12))
        guest_call(sub_00021780,1,WORD_AT(sounds+8));
}
#include "pc_audio_menu.inc"
#include "pc_profile_accept.inc"
#include "pc_weapon_slots_guest.inc"
#include "pc_network_bot_lifecycle.inc"
#include "pc_network_doors_guest.inc"

#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
#include "pc_character_corpses.inc"
#endif
/* Only the current host-owned bot replica may produce a local cosmetic copy.
   The caller owns per-generation deduplication; never copy a respawned body. */
int pc_network_bots_preserve_corpse(uint32_t entity,uint32_t spawn)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    static uint32_t copied_entity[16],copied_spawn[16],copied_pool,copied_match,copied_host;
    const uint32_t pool=WORD_AT(0x007356d8u);
    const uint8_t *config=(const uint8_t *)((uintptr_t)0x007de400u+g_xbox_mem_offset);
    const unsigned humans=config[0],bots=config[2];
    if(!pool || !humans || !bots || bots>10u || humans+bots>16u ||
       WORD_AT(0x0076b140u)!=2u || WORD_AT(0x0076b1a4u)!=15u ||
       !guest_writable(entity,0x25cu) || WORD_AT(entity+0x258u)!=spawn) return 0;
    const uint32_t match=config[0x99]|((uint32_t)config[0x54]<<8)|
        ((uint32_t)config[0x55]<<16)|((uint32_t)config[0x56]<<24);
    const uint32_t host=WORD_AT(0x00774040u);
    if(pool!=copied_pool || match!=copied_match || host!=copied_host) {
        memset(copied_entity,0,sizeof copied_entity);memset(copied_spawn,0,sizeof copied_spawn);
        copied_pool=pool;copied_match=match;copied_host=host;
    }
    const uint32_t actor=WORD_AT(entity+0x7cu);
    for(unsigned slot=humans;slot<humans+bots;slot++) if(actor==pool+slot*0xea0u) {
        if(copied_entity[slot]==entity && copied_spawn[slot]==spawn) return 1;
        if(!pc_character_preserve_corpse(actor,entity)) return 0;
        copied_entity[slot]=entity;copied_spawn[slot]=spawn;return 1;
    }
#else
    (void)entity;(void)spawn;
#endif
    return 0;
}

/* Recreate only a missing guest body using the original Arcade constructor.
 * Publish its actor-list entry only after construction, retaining scores. */
uint32_t pc_network_bots_revive(unsigned slot)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_000DAC30(void),sub_000D7570(void);
    const uint32_t pool=WORD_AT(0x007356d8u);
    const unsigned humans=*(uint8_t *)((uintptr_t)0x007de400u+g_xbox_mem_offset);
    const unsigned bots=*(uint8_t *)((uintptr_t)0x007de402u+g_xbox_mem_offset);
    uint32_t actor,entity,character,variant;
    if(!humans || !bots || bots>10u || humans+bots>16u || slot<humans || slot>=humans+bots ||
       !pool || WORD_AT(0x0076b140u)!=2u || WORD_AT(0x0076b1a4u)!=15u) return 0;
    actor=pool+slot*0xea0u;
    if(!guest_writable(actor,0xea0u) || WORD_AT(actor)) return 0;
    character=*(uint8_t *)((uintptr_t)(0x007de414u+slot)+g_xbox_mem_offset);
    variant=(uint32_t)(int32_t)*(int8_t *)((uintptr_t)(0x007de444u+slot)+g_xbox_mem_offset);
    entity=guest_call(sub_000DAC30,10,character,character,(uint32_t)slot,
        0u,0u,0u,0u,UINT32_MAX,1u,variant);
    if(!entity || !guest_writable(entity,0x25cu) || WORD_AT(actor)!=entity ||
       WORD_AT(entity+0x7cu)!=actor) return 0;
    /* AI table (relocated by actors-list.json; see pc_network_bot_lifecycle.inc) */
    WORD_AT(PC_GUEST_AI_TABLE+(slot-humans)*4u)=entity;
    guest_call(sub_000D7570,1,actor);
    pc_network_bots_register_body(actor,entity);
    return entity;
#else
    (void)slot;return 0;
#endif
}
void pc_network_bots_entity_refresh(uint32_t entity)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_0009FBE0(void);
    if(guest_writable(entity,0x2e8u)) {
        /* +32 is the transform MODE, not a dirty flag. +28 bit 0x1000
           invalidates the cached rotation consumed by sub_000A14B0. */
        WORD_AT(entity+0x28u)|=0x1000u;
        guest_call(sub_0009FBE0,1,entity);
        /* Original A7360 also invalidates the room-dependent clipping modes
           after movement. A1AB0 otherwise trusts the old plane/transform cache
           at+2b4, even after9FBE0 selected a different room. */
        WORD_AT(entity+0x2b4u)|=0x80000000u;
    }
#else
    (void)entity;
#endif
}
/* 9FBE0 retains the previous primary room whenever the new bounds overlap it.
   Replicas skip the host's movement/AI room selection. A1EA0 indexes render
   candidates by primary room alone, so a stale overlapping room hides an actor
   before A2430 can even test its portal rectangle. Keep local overlap data,
   but select the authoritative primary when it belongs to those bounds. */
void pc_network_bots_entity_room(uint32_t entity,uint32_t room)
{
#ifdef _WIN32
    const unsigned scene_rooms=WORD_AT(0x007b975cu);
    if(!guest_writable(entity,0x2d8u) || !room || room>200u || room>scene_rooms) return;
    const unsigned count=*(const uint8_t *)((uintptr_t)(entity+0x30u)+g_xbox_mem_offset);
    if(count>10u) return;
    for(unsigned i=0;i<count;i++) {
        if(WORD_AT(entity+0x38u+i*4u)==room) {
            if(WORD_AT(entity+0x34u)!=room) {
                WORD_AT(entity+0x34u)=room;
                WORD_AT(entity+0x2b4u)|=0x80000000u;
            }
            return;
        }
    }
#else
    (void)entity;(void)room;
#endif
}
#include "pc_physical_state.h"
/* Original165690/1679D0 access a512-byte local physics record by handle slot.
   Its full generation token and world owner must match before reading it. */
static uint32_t pc_rigid_body_record(uint32_t entity)
{
    if(!guest_writable(entity,0x2e8u)) return 0;
    const uint32_t handle=WORD_AT(entity+0x80u),pool=WORD_AT(0x0074c458u),owners=WORD_AT(0x0074c46cu);
    const uint32_t index=handle&65535u,record=pool+index*512u,owner=owners+index*4u;
    if(!handle || !pool || !owners || !guest_writable(record,512u) ||
       !guest_writable(owner,4u) || WORD_AT(record+0x1e4u)!=handle || WORD_AT(owner)!=entity) return 0;
    return record;
}
void pc_rigid_body_capture(PcRigidBodyState *state,uint32_t entity)
{
    memset(state,0,sizeof *state);
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    const uint32_t record=pc_rigid_body_record(entity);
    if(!record) return;
    state->present=1;
    for(unsigned r=0;r<3u;r++) memcpy(state->rotation+r*3u,(const void *)((uintptr_t)(record+r*16u)+g_xbox_mem_offset),12);
    memcpy(state->position,(const void *)((uintptr_t)(record+0x140u)+g_xbox_mem_offset),12);
    memcpy(state->velocity,(const void *)((uintptr_t)(record+0x14cu)+g_xbox_mem_offset),12);
    memcpy(state->angular,(const void *)((uintptr_t)(record+0x128u)+g_xbox_mem_offset),12);
    if(!pc_rigid_body_valid(state)) memset(state,0,sizeof *state);
#else
    (void)entity;
#endif
}
void pc_rigid_body_pause(uint32_t entity)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_001677E0(void);
    if(pc_rigid_body_record(entity)) guest_call(sub_001677E0,1,WORD_AT(entity+0x80u));
#else
    (void)entity;
#endif
}
void pc_rigid_body_remove(uint32_t entity)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_00170ED0(void);
    if(pc_rigid_body_record(entity)) guest_call(sub_00170ED0,1,entity);
#else
    (void)entity;
#endif
}
int pc_rigid_body_present(uint32_t entity,const PcRigidBodyState *state)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_00165D80(void),sub_00165A40(void),sub_00167CA0(void),sub_00167CE0(void),sub_00167BC0(void);
    const uint32_t frame=g_esp,record=pc_rigid_body_record(entity);
    if(!state->present || !pc_rigid_body_valid(state) || !record || frame<512u ||
       !guest_writable(frame-512u,512u)) return 0;
    const uint32_t scratch=frame-128u,handle=WORD_AT(entity+0x80u);
    float rotation[16]={0};rotation[15]=1.f;
    for(unsigned r=0;r<3u;r++) memcpy(rotation+r*4u,state->rotation+r*3u,12);
    memcpy((void *)((uintptr_t)scratch+g_xbox_mem_offset),rotation,64);
    memcpy((void *)((uintptr_t)(scratch+64u)+g_xbox_mem_offset),state->position,12);
    memcpy((void *)((uintptr_t)(scratch+76u)+g_xbox_mem_offset),state->velocity,12);
    memcpy((void *)((uintptr_t)(scratch+88u)+g_xbox_mem_offset),state->angular,12);
    g_esp=frame-256u;
    guest_call(sub_00165D80,3,handle,scratch,0u);
    guest_call(sub_00167CA0,2,handle,scratch+64u);
    guest_call(sub_00167CE0,2,handle,scratch+76u);
    guest_call(sub_00167BC0,2,handle,scratch+88u);
    guest_call(sub_00165A40,1,handle);
    g_esp=frame;return 1;
#else
    (void)entity;(void)state;return 0;
#endif
}
#include "pc_character_ragdoll.inc"
/* Share the contiguous animation slice across both NPC protocols. */
_Static_assert(sizeof(PcCharacterPose)==232,"Character pose wire layout");
_Static_assert(offsetof(PcNetworkBotState,shot)-offsetof(PcNetworkBotState,clip)==sizeof(PcCharacterPose),"Bot pose slice");
void pc_character_pose_present(uint32_t entity,const PcCharacterPose *pose)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_000966E0(void);
    uint32_t model,speed;
    PcCharacterPose local_pose=*pose;
    local_pose.clip=pc_character_ragdoll_clip(entity,pose->clip);
    local_pose.next_clip=pc_character_ragdoll_clip(entity,pose->next_clip);
    if(local_pose.clip<0 || local_pose.next_clip<0) return;
    pose=&local_pose;
    const int32_t clip=pose->clip;
    int16_t next_index;
    if(!guest_writable(entity,0x238u) || !pc_character_pose_valid(pose)) return;
    model=WORD_AT(entity+4u);
    if(!guest_writable(model,0x200u)) return;
    if((int32_t)WORD_AT(model+0xd4u)!=clip) {
        memcpy(&speed,pose->clip_channels+11,4);
        guest_call(sub_000966E0,3,model,(uint32_t)clip,speed);
    }
    memcpy((void *)((uintptr_t)(model+0xdcu)+g_xbox_mem_offset),pose->clip_channels,72);
    WORD_AT(model+0x124u)=pose->clip_cycle;WORD_AT(model+0x128u)=pose->clip_flags&~0xc00u;
    /* The original character animator crossfades a second numeric clip block
       into the first. Resolve its asset index locally; never copy host handles. */
    next_index=*(int16_t *)((uintptr_t)(0x007e03c0u+(uint32_t)pose->next_clip*2u)+g_xbox_mem_offset);
    WORD_AT(model+0x12cu)=(uint32_t)pose->next_clip;WORD_AT(model+0x130u)=(uint32_t)(int32_t)next_index;
    memcpy((void *)((uintptr_t)(model+0x134u)+g_xbox_mem_offset),pose->next_channels,72);
    WORD_AT(model+0x17cu)=pose->next_cycle;WORD_AT(model+0x180u)=pose->next_flags&~0xc00u;
    /* US5AFB0 resolves A0/A4 through the local clip table. A mask/enable bit
       alone invokes that sampler with clip0, which may not even be loaded. */
    const uint32_t limb_first=pose->limb_clips_flags&4095u;
    const uint32_t limb_second=(pose->limb_clips_flags>>12)&4095u;
    uint32_t limb_flags=(pose->limb_clips_flags>>24)&31u;
    const uint32_t assets=WORD_AT(0x007e3954u);
    int16_t limb_index[2];
    memcpy(limb_index,(const void *)((uintptr_t)(0x007e03c0u+limb_first*2u)+g_xbox_mem_offset),2);
    memcpy(limb_index+1,(const void *)((uintptr_t)(0x007e03c0u+limb_second*2u)+g_xbox_mem_offset),2);
    for(unsigned i=0;pose->limb_mask && !(limb_flags&1u) &&
        i<(pose->overlay_phase?2u:1u);i++) {
        const uint32_t cell=assets+(uint32_t)(uint16_t)limb_index[i]*4u;
        if(limb_index[i]<0 || !assets || !guest_writable(cell,4u) ||
           !guest_writable(WORD_AT(cell),0x20u)) limb_flags=1u;
    }
    WORD_AT(model+0x9cu)=pose->limb_mask;
    WORD_AT(model+0xa0u)=limb_first;WORD_AT(model+0xa4u)=limb_second;
    WORD_AT(model+0xd0u)=limb_flags;
    memcpy((void *)((uintptr_t)(model+0xccu)+g_xbox_mem_offset),&pose->limb_elapsed,4);
    const uint32_t actor=WORD_AT(entity+0x7cu);
    if(guest_writable(actor,0xea0u) && WORD_AT(actor)==entity)
        memcpy((void *)((uintptr_t)(actor+0xb08u)+g_xbox_mem_offset),&pose->aim_frame,4);
    WORD_AT(model+0xa8u)=pose->overlay_phase;
    memcpy((void *)((uintptr_t)(model+0xacu)+g_xbox_mem_offset),pose->overlay_channels,32);
    memcpy((void *)((uintptr_t)(model+0x198u)+g_xbox_mem_offset),pose->blend_channels,12);
    /* 0xc00 carries pending root translation/rotation, already included in
       the host's body transform. Do not apply it twice. Bone buffers belong
       to the frame arena: evaluate in the normal animation pass, not here.
       sub_00096C20 is lighting preparation, not skeleton evaluation. */
#else
    (void)entity;(void)pose;
#endif
}
void pc_network_bots_present(uint32_t entity,const PcNetworkBotState *state)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    uint32_t actor;unsigned hand;
    if(!guest_writable(entity,0x238u)) return;
    actor=WORD_AT(entity+0x7cu);
    if(guest_writable(actor,0xea0u)) for(hand=0;hand<2u;hand++) {
        uint32_t weapon=WORD_AT(actor+0x18cu+hand*0x130u);
        if(guest_writable(weapon,0x2cu)) {
            if(state->body_present && state->health>0.f && (state->entity_flags&1u)) WORD_AT(weapon+0x28u)|=1u;
            else WORD_AT(weapon+0x28u)&=~1u;
        }
    }
    if(state->body_present) {
        pc_character_ragdoll_present(entity,&state->ragdoll);
        PcCharacterPose pose;memcpy(&pose,&state->clip,sizeof pose);
        pc_character_pose_present(entity,&pose);
    }
#else
    (void)entity;(void)state;
#endif
}
/* Replica body effects need their original material pass even while AI is
   frozen. Keep the host's fade/cycle numbers; only local model bindings change. */
void pc_character_camo_present(uint32_t entity)
{
#ifdef _WIN32
    extern void sub_0011F7E0(void),sub_0011D510(void);
    static uint32_t bodies[32],spawns[32];static unsigned char active[32];
    if(WORD_AT(0x0076b140u)!=2u || !guest_writable(entity,0x25cu)) return;
    const uint32_t actor=WORD_AT(entity+0x7cu);
    if(!guest_writable(actor,0xea0u) || WORD_AT(actor)!=entity) return;
    const unsigned slot=WORD_AT(actor+8u);if(slot>=32u) return;
    const uint32_t spawn=WORD_AT(entity+0x258u);
    if(bodies[slot]!=entity || spawns[slot]!=spawn) {
        bodies[slot]=entity;spawns[slot]=spawn;active[slot]=0;
    }
    PcCharacterCamo state;
    pc_character_camo_capture(&state,(const uint8_t *)((uintptr_t)actor+g_xbox_mem_offset));
    if(!pc_character_camo_valid(&state)) return;
    const int enabled=(state.flags&0x10u)!=0;
    if(!enabled && !active[slot]) return;
    GuestRegisters saved;save_registers(&saved);
    if(enabled) {
        /* Disable the guest's independent random cloak cycle. The original
           cosmetic pass may advance temporary fade values for this frame;
           restore all authoritative numbers and flags after its model writes. */
        WORD_AT(actor+0xc6cu)&=~0x01000000u;g_esi=actor+0xc68u;
        guest_call(sub_0011F7E0,0u);
        pc_character_camo_apply((uint8_t *)((uintptr_t)actor+g_xbox_mem_offset),&state);
    } else {
        /* Original fade endpoint:127 is full opacity. Resolve model handles
           through the original actor effect selector; never copy host models. */
        guest_call(sub_0011D510,5u,actor+0xc68u,3u,15u,4u,127u);
    }
    active[slot]=(unsigned char)enabled;restore_registers(&saved);
#else
    (void)entity;
#endif
}
void pc_network_bots_pose_weapons(uint32_t entity)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_001BE870(void),sub_000A0860(void),sub_000A2B50(void);
    float health;
    if(!guest_writable(entity,0x2e8u)) return;
    memcpy(&health,(void *)((uintptr_t)(entity+0x1ccu)+g_xbox_mem_offset),4);
    if(health>0.f && (WORD_AT(entity+0x28u)&1u)) {
        const uint32_t owner=WORD_AT(entity+0x7cu);
        /* Validate ownership before native routines dereference the hands. */
        if(WORD_AT(entity+0x20u)!=8u || !guest_writable(owner,0xea0u) ||
           WORD_AT(owner)!=entity || (WORD_AT(entity+0x28u)&0x80000000u))return;
        /* Only after the engine has allocated/evaluated this frame's bones. */
        guest_call(sub_001BE870,2,entity,0u);
        guest_call(sub_001BE870,2,entity,1u);
        const uint32_t actor=WORD_AT(entity+0x7cu),model=WORD_AT(entity+4u);
        if(!guest_writable(actor,0xea0u) || WORD_AT(actor)!=entity ||
           !guest_writable(model,0x200u) || !guest_writable(WORD_AT(model+0x10u),64u) ||
           !(WORD_AT(entity+0x28u)&0x200000u)) return;
        for(unsigned hand=0;hand<2u;hand++) {
            const uint32_t record=actor+0xa4u+hand*0x130u,weapon=WORD_AT(record+0xe8u);
            if(!guest_writable(weapon,0x2e8u) || WORD_AT(weapon+0x20u)!=0x20u ||
               WORD_AT(weapon+0x7cu)!=record || WORD_AT(record+0xecu)!=actor ||
               WORD_AT(weapon+0x78u)!=model || (WORD_AT(weapon+0x28u)&0x80000000u)) continue;
            const uint32_t wm=WORD_AT(weapon+4u);
            if(!guest_writable(wm,0x200u) || !guest_writable(WORD_AT(wm+0x10u),64u)) continue;
            /* Rebuild from this frame's corrected arm bones, then update the
               world/lighting origin. Do not wait for a later entity-list pass. */
            guest_call(sub_000A0860,1,weapon);
            guest_call(sub_000A2B50,1,weapon);
        }
    }
#else
    (void)entity;
#endif
}
/* Send the original reliable hit request without predicting NPC health/death.
   The normal serializer still checks local ownership of the damage source. */
void pc_network_bots_request_hit(uint32_t context)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_0035C870(void);
    if(guest_writable(context,0x58u)) guest_call(sub_0035C870,1,context);
#else
    (void)context;
#endif
}
/* Announce only a confirmed increase in the host's victim score column.
   Do not replay the damage/death routine: it mutates health, scores and models. */
int pc_network_bots_kill_notice(unsigned victim,unsigned killer)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_000CF440(void);
    uint32_t pool=WORD_AT(0x007356d8u),players=WORD_AT(0x007b0c48u),player,source;
    unsigned humans=*(uint8_t *)((uintptr_t)0x007de400u+g_xbox_mem_offset);
    if(killer>=humans || victim>=16u || killer==victim) return 1;
    if(!guest_writable(pool,16u*0xea0u) || !guest_writable(players,humans*0x1584u)) return 0;
    player=players+killer*0x1584u;
    if((int32_t)WORD_AT(player+4u)<0) return 1; /* remote player's kill */
    source=WORD_AT(player+0x14u);
    if(!WORD_AT(player+8u) || !guest_writable(source,0x25cu) ||
       WORD_AT(source+0x7cu)!=pool+killer*0xea0u) return 0;
    /* The normal localized "You killed" HUD path uses the victim actor;
       unlike the announcer it needs neither a corpse nor a damage context. */
    guest_call(sub_000CF440,2,player,pool+victim*0xea0u);
    return 1;
#else
    (void)victim;(void)killer;
    return 1;
#endif
}
void pc_network_bots_present_shot(uint32_t entity,const PcNetworkBotShot *shot)
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_001BB5C0(void);
    uint32_t actor,target,pool,previous_target,weapon,result;
    if(!guest_writable(entity,0x25cu) || shot->hand>1u || shot->mode>1u || shot->flags>1u ||
       shot->weapon<0 || shot->weapon>=66 ||
       (shot->target_slot!=UINT32_MAX && shot->target_slot>=(pc_online_mode()==PC_ONLINE_STORY?32u:16u)) ||
       WORD_AT(0x0076b140u)!=2u || WORD_AT(0x0076b1a4u)!=15u) return;
    actor=WORD_AT(entity+0x7cu);pool=WORD_AT(0x007356d8u);
    if(!guest_writable(actor,0xea0u) || !guest_writable(pool,(pc_online_mode()==PC_ONLINE_STORY?32u:16u)*0xea0u)) return;
    target=shot->target_slot==UINT32_MAX?0u:WORD_AT(pool+shot->target_slot*0xea0u);
    if(target && !guest_writable(target,0x25cu)) return;
    weapon=actor+0xa4u+shot->hand*0x130u;
    /* A late shot from the previous weapon must not use the new model. */
    if(WORD_AT(weapon+0x30u)!=(uint32_t)shot->weapon ||
       (pc_network_bot_shot_needs_model(shot->weapon) && !guest_writable(WORD_AT(weapon+0xe8u),0x24u))) return;
    previous_target=WORD_AT(actor+4u);WORD_AT(actor+4u)=target;
    /* Preserve local model/owner handles at weapon + E8/EC. */
    memcpy((void *)((uintptr_t)weapon+g_xbox_mem_offset),shot->transform,48);
    memcpy((void *)((uintptr_t)(actor+0xb88u)+g_xbox_mem_offset),shot->aim,12);
    memcpy((void *)((uintptr_t)(actor+0xbb4u)+g_xbox_mem_offset),shot->muzzle,12);
    result=guest_call(sub_001BB5C0,4,entity,shot->hand,shot->mode,shot->flags);
    WORD_AT(actor+4u)=previous_target;
    {
        static unsigned traces;
        const char *path=getenv("TSFP_BOT_TRACE");
        if(path && *path && traces<128u) {
            char name[1024];FILE *log;
            if(snprintf(name,sizeof name,"%s.shots",path)<(int)sizeof name) {
                log=fopen(name,traces++?"a":"w");
                if(log) {fprintf(log,"slot=%u serial=%u weapon=%d hand=%u mode=%u result=%u\n",
                    WORD_AT(actor+8u),shot->serial,shot->weapon,shot->hand,shot->mode,result);fclose(log);}
            }
        }
    }
#else
    (void)entity;(void)shot;
#endif
}
#include "pc_developer_match_menu.inc"
#include "pc_arcade_weapons.inc"
static uint32_t network_bots_host_mode,developer_match_build_menu;
static void developer_match_button(uint32_t callsite) {
    /* Insert before Music while the native compact option style is active.
       The original row then restores its own selector/builder context. */
    if(callsite!=0x002C8010u||!developer_match_build_menu)return;
    GuestRegisters r;save_registers(&r);
    uint32_t mode=WORD_AT(0x78AD2Cu);WORD_AT(0x78AD2Cu)=network_bots_host_mode;
    developer_match_add(developer_match_build_menu);WORD_AT(0x78AD2Cu)=mode;
    restore_registers(&r);
}
void pc_network_bots_menu(void (*original)(void))
{
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    extern void sub_002C78F0_gen(void);
    uint32_t menu=WORD_AT(g_esp+4u);
    int add=original==sub_002C78F0_gen;
    const uint32_t mode=WORD_AT(0x0078AD2Cu);
    uint32_t previous_host_mode=network_bots_host_mode,previous_build_menu=developer_match_build_menu;
    uint32_t real_mode=network_bots_host_mode?network_bots_host_mode:mode;
    const int host=WORD_AT(0x0076B108u) && WORD_AT(0x0076B140u)==1u &&
        real_mode>=11u && real_mode<=13u;
    /* Only the synchronous menu construction sees Arcade's setup mode. This
       runs the title's own Bot Set row, dropdown, edit callback, positioning
       and footer layout; the transport and installed callbacks stay original.
       Restore the real mode before returning to the lobby or processing input. */
    if(host) {
        network_bots_host_mode=real_mode;
        WORD_AT(0x0078AD2Cu)=9u;
#ifdef _WIN32
        _putenv_s("TSFP_NETWORK_BOTS","1");
#else
        setenv("TSFP_NETWORK_BOTS","1",1);
#endif
    }
    if(add&&host)developer_match_build_menu=menu;
    original();
    if(host) WORD_AT(0x0078AD2Cu)=mode;
    developer_match_build_menu=previous_build_menu;network_bots_host_mode=previous_host_mode;
#else
    original();
#endif
}
#include "pc_pause_settings.inc"
static int menu_video_tabs_poll(uint32_t menu);
static void menu_video_tabs_flush(void);
#include "pc_menu_mouse_guest.inc"
/* Identify this menu by its callback table, never the game phase alone. */
static int video_font_menu(uint32_t menu)
{
    return current_menu && storage && menu==current_menu && guest_writable(menu,8) &&
           WORD_AT(menu+4u)==storage;
}
static int audio_font_menu(uint32_t menu)
{
    return audio_menu && menu==audio_menu && guest_writable(menu,8) && WORD_AT(menu+4u)==0x0052377cu;
}
#include "pc_display_ui.inc"
static uint32_t bits(float f) { uint32_t u; memcpy(&u,&f,4); return u; }
#include "pc_settings_spacing.inc"
#include "pc_kill_feed_guest.inc"
#include "pc_tutorial_ui.inc"
#include "pc_keycaps.inc"
#include "pc_mapmaker_prompts.inc"

/* The title's focus painter takes (menu, row, float bounds[4]). Replace
 * every shared focus bar, retaining native background, tint and fade. */
extern void sub_002D9390(void);
void pc_display_menu_highlight(void (*original)(void))
{
    extern void sub_00072510(void), sub_00019D70(void), sub_0001EFB0(void);
    uint32_t menu=WORD_AT(g_esp+4),rect=WORD_AT(g_esp+12),style;
    uint32_t item=WORD_AT(g_esp+8);
    if(menu==current_menu && guest_writable(menu,8) && WORD_AT(menu+4)==storage &&
       page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART && guest_writable(item,0x18) && WORD_AT(item+0x14)==120u) {
        g_esp+=4;return;
    }
    /* Controls and Audio headers paint their individual tabs, like Video. */
    if((controls_font_menu(menu) || audio_font_menu(menu)) && guest_writable(item,0x18) &&
       WORD_AT(item+0x14)==(audio_font_menu(menu)?140u:130u)) {
        g_esp+=4;return;
    }
    float bounds[4],fade;
    int left,top,right,bottom,radius=6;
    uint32_t color;
    if(!guest_writable(menu,0xf8) || !guest_writable(rect,16) ||
       !guest_writable(style=WORD_AT(menu+0x20),0x80)) {
        original();return;
    }
    memcpy(bounds,(void *)((uintptr_t)rect+g_xbox_mem_offset),sizeof bounds);
    memcpy(&fade,(void *)((uintptr_t)(menu+0xf4)+g_xbox_mem_offset),4);
    left=(int)bounds[0];top=(int)bounds[1];
    right=(int)bounds[2];bottom=(int)bounds[3];
    if(right-left<12 || bottom-top<12){original();return;}
    if(original!=sub_002D9390)guest_call(sub_00072510,2,menu,(uint32_t)(int)(127.f*fade));
    guest_call(sub_00019D70,1,original==sub_002D9390?2u:8u);
    int settings=video_font_menu(menu) || controls_font_menu(menu) || audio_font_menu(menu);
    color=guest_call(sub_00154FE0,2,settings?0x354b6448u:original==sub_002D9390?0x2f3c503cu:WORD_AT(style+0x74),bits(fade));
    /* Circular six-unit corners; disjoint strips avoid alpha accumulation. */
    for(int y=0;y<bottom-top;y++) {
        static const unsigned inset[6]={4,2,1,1,0,0};
        int edge=y<radius?y:bottom-top-1-y;
        unsigned cut=edge<radius?inset[edge]:0;
        int end=edge>=radius?bottom-top-radius:y+1;
        guest_call(sub_0001EFB0,5,(uint32_t)(left+cut),(uint32_t)(top+y),
            (uint32_t)(right-cut),(uint32_t)(top+end),color);
        y=end-1;
    }
    g_esp+=4;
}
/* Frontend style dispatches its focus painter indirectly; paused menus may
 * use the generic painter instead. Both use the same rounded geometry. */
static void display_highlight_draw(void) { pc_display_menu_highlight(sub_002D9390); }
/* Reuse the title's Settings actions and profile selector. Cheats lives in
 * Extras alongside Unlock Content. The native back/save flow is unchanged. */
static void settings_build(void)
{
    extern void sub_0003D7B0(void),sub_001CD120(void),sub_00069720(void);
    extern void sub_00071CF0(void);
    static uint32_t video_caption;
    GuestRegisters r;uint32_t menu=WORD_AT(g_esp+4);save_registers(&r);
    if(!video_caption) {
        const char label[]="Video Options";
        video_caption=xbox_HeapAlloc(sizeof label,4);
        if(video_caption)memcpy((void *)((uintptr_t)video_caption+g_xbox_mem_offset),label,sizeof label);
    }
    guest_call(sub_00075B70,5,0x8008000u,guest_call(sub_0003D7B0,1,0x409u),bits(70.f),0u,0x002CBFA0u);
    WORD_AT(menu+0x218)=9u;
    guest_call(sub_00071B10,4,1u,bits(2.f),1u,1u);
    guest_call(sub_00071C50,1,0x26200u);
    guest_call(sub_00079D60_gen,6,audio_options_caption(),UINT32_MAX,0u,0u,0x002CBE10u,0u);
    guest_call(sub_00079D60_gen,6,video_caption,UINT32_MAX,0u,0u,PC_DISPLAY_MENU_CALLBACK,0u);
    guest_call(sub_00079D60_gen,6,controls_caption(),UINT32_MAX,0u,0u,0x002CBE50u,0u);
    if(WORD_AT(0x005236C4u)>1u) {
        uint32_t selector=guest_call(sub_00079D60_gen,6,guest_call(sub_0003D7B0,1,0x39Cu),0u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0xA000u,0u);
        for(uint32_t i=0;i<WORD_AT(0x005236C4u);i++)
            guest_call(sub_000717D0,1,guest_call(sub_00069720,1,i));
        guest_call(sub_00071CF0,2,selector,0x002CBEE0u);
        guest_call(sub_00075430,2,selector,WORD_AT(0x0078AD34u));
    }
    guest_call(sub_00079D60_gen,6,0x0047602Cu,1u,0u,0u,0x002CBEC0u,0u);
    guest_call(sub_000771D0,1,menu);
    restore_registers(&r);g_esp+=4;
}
static void row(int id,const char *label)
{
    guest_call(sub_00079D60_gen,6,text_at(id+1,"%s",label),(uint32_t)id,0u,0u,SELECT_CB,0u);
}
static void fov_label(void) { text_at(8,"Vertical FOV"); text_at(85,"Weapon FOV"); text_at(87,"Crosshair Size"); }
#if defined(_WIN32) || defined(TSFP_NATIVE_DISPLAY)
static void menu_slider_crosshair_pointer(float x,float left,float width)
{
    if(page!=DISPLAY_VIEW)return;
    int minimum=PC_CROSSHAIR_SIZE_MIN;
    int maximum=PC_CROSSHAIR_SIZE_MAX;
    int value=minimum+5*(int)pc_menu_slider_value(x,left,width,(maximum-minimum)/5);
    staged_crosshair=value;
    fov_label();
}
static void menu_slider_weapon_fov_pointer(float x,float left,float width)
{
    if(page==DISPLAY_VIEW) {
        staged_weapon_fov=PC_FOV_MIN+(int)pc_menu_slider_value(x,left,width,PC_FOV_MAX-PC_FOV_MIN);
        fov_label();
    }
}
static void menu_slider_fov_pointer(float x,float left,float width)
{
    unsigned value=pc_menu_slider_value(x,left,width,PC_FOV_MAX-PC_FOV_MIN);
    if(page==DISPLAY_VIEW) {
        staged_fov=PC_FOV_MIN+(int)value;
        fov_label();
    }
}
#endif
/* Values share the row font and visible glyph centre, with a fixed gap before
 * the slider. Keep the existing bar and pointer geometry unchanged. */
static uint32_t fov_value_measure;
static void fov_value_draw(uint32_t menu,uint32_t item,int id,const float bounds[4])
{
    extern void sub_00041DC0(void);
    if(!guest_writable(item,0x20))return;
    if(!fov_value_measure)fov_value_measure=xbox_HeapAlloc(8,4);
    if(!fov_value_measure)return;
    uint32_t caption=id==15?text_at(89,"%d%%",staged_crosshair):
        id==12?text_at(88,"%d",staged_weapon_fov):text_at(86,"%d",staged_fov);
    uint32_t saved_font=WORD_AT(0x6b93b4),font=WORD_AT(item+0x1c);
    if(font!=saved_font){guest_call(sub_00022FF0,0);guest_call(sub_0003FA10,1,font);}
    uint32_t align=WORD_AT(0x7e7260);WORD_AT(0x7e7260)=0;
    guest_call(sub_0003FCF0,4,fov_value_measure,fov_value_measure+4,caption,0u);
    float width=FLOAT_AT(fov_value_measure),height=FLOAT_AT(fov_value_measure+4);
    if(isfinite(width) && width>0.f && isfinite(height) && height>0.f) {
        float y=pc_ui_caption_y(bounds[1],bounds[3]-bounds[1],height,settings_row_text_top(caption));
        uint32_t color=guest_call(sub_00154FE0,2,WORD_AT(menu+0x18c)==(uint32_t)id?0x405a7f7fu:0x7f7f7f7fu,WORD_AT(menu+0xf4));
        guest_call(sub_00041DC0,4,bits((float)(int)(bounds[2]-102.f)-10.f-width),bits(y),caption,color);
    }
    WORD_AT(0x7e7260)=align;
    if(font!=saved_font){guest_call(sub_00022FF0,0);guest_call(sub_0003FA10,1,saved_font);}
}
static void fov_draw(void)
{
    GuestRegisters r;
    uint32_t menu=WORD_AT(g_esp+4), rect=WORD_AT(g_esp+12);
    uint32_t item=WORD_AT(g_esp+8);
    int weapon=guest_writable(item,0x18) && WORD_AT(item+0x14)==12;
    int id=guest_writable(item,0x18)?(int)WORD_AT(item+0x14):-1;
    save_registers(&r);
    if(guest_writable(menu,0xf8) && guest_writable(rect,16)) {
        float bounds[4]; uint32_t dark,light;
        memcpy(bounds,(void *)((uintptr_t)rect+g_xbox_mem_offset),sizeof bounds);
        dark=guest_call(sub_00154FE0,2,0x11193c7fu,WORD_AT(menu+0xf4));
        light=guest_call(sub_00154FE0,2,0x69737f7fu,WORD_AT(menu+0xf4));
#if defined(_WIN32) || defined(TSFP_NATIVE_DISPLAY)
        if(page==DISPLAY_VIEW)
            menu_slider_capture(id==15?MENU_CROSSHAIR_SIZE:weapon?MENU_WEAPON_FOV:MENU_FOV,menu,item,
                (float)(int)(bounds[2]-102.f),(float)(int)((bounds[1]+bounds[3]-8.f)*.5f),100.f,8.f);
#endif
        /* Original sensitivity-slider painter, in the menu's logical units. */
        guest_call(sub_000814B0,9,bits(id==15?(float)(staged_crosshair-PC_CROSSHAIR_SIZE_MIN)/(PC_CROSSHAIR_SIZE_MAX-PC_CROSSHAIR_SIZE_MIN):weapon?(float)(staged_weapon_fov-PC_FOV_MIN)/(PC_FOV_MAX-PC_FOV_MIN):(float)(staged_fov-PC_FOV_MIN)/(PC_FOV_MAX-PC_FOV_MIN)),
            (uint32_t)(int)(bounds[2]-102.f),(uint32_t)(int)((bounds[1]+bounds[3]-8.f)*.5f),
            100u,8u,dark,dark,light,0u);
        fov_value_draw(menu,item,id,bounds);
    }
    restore_registers(&r); g_esp+=4;
}
static void refresh(int next,int selected);
static int graphics_restart_dirty(void)
{
    TsfpGraphicsOptions saved=pc_graphics_get();
    return staged_msaa!=saved.msaa || staged_supersampling!=saved.supersampling;
}
static int graphics_dirty(void)
{
    TsfpGraphicsOptions saved=pc_graphics_get();
    return graphics_restart_dirty() || staged_anisotropy!=saved.anisotropy ||
        staged_ao!=saved.ambient_occlusion || staged_cache!=saved.shader_cache;
}
static void filter_modes(void)
{
    mode_count=pc_display_filter_modes(all_modes,all_mode_count,selected_aspect,
        staged,modes,PC_DISPLAY_MODE_CAPACITY,&selected_mode);
    if(mode_count)staged=modes[selected_mode];
}
static void small_note(int slot,const char *label)
{
    uint32_t item=guest_call(sub_00079D60_gen,6,text_at(slot,"\vs75%s\vs100",label),(uint32_t)slot,4u,0u,0u,0u);
    /* Preserve native size escapes instead of uppercasing them into icons. */
    if(guest_writable(item,0x2c))WORD_AT(item+0x28)&=~0x2000u;
}
static int mode_equal(PcDisplayMode a,PcDisplayMode b)
{ return a.width==b.width && a.height==b.height; }
static int display_dirty(void)
{
    return staged_renderer!=applied_renderer || staged_fullscreen!=previous_fullscreen || !mode_equal(staged,previous) || staged_fov!=previous_fov || staged_weapon_fov!=previous_weapon_fov || staged_crosshair!=previous_crosshair ||
        staged_vsync!=applied_vsync || staged_rate!=applied_rate || texture_choice!=applied_texture || staged_subtitles!=applied_subtitles || staged_aa!=applied_aa || graphics_dirty();
}
static void update_apply(void)
{
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART && guest_writable(apply_row,0x2c)) {
        /* Native disabled-row bit: gray paint and no keyboard/mouse action. */
        if(display_dirty())WORD_AT(apply_row+0x28)&=~1u;
        else WORD_AT(apply_row+0x28)|=1u;
    }
}
#include "pc_graphics_menu.inc"
#include "pc_video_tabs.inc"
#include "pc_update_notice.inc"
#include "pc_online_notice.inc"
#include "pc_audio_tabs.inc"
static void labels(void)
{
    hud_row=watermark_row=renderer_row=0;
    vsync_row=window_mode_row=weapon_fov_row=resolution_row=aspect_row=texture_row=rate_row=subtitle_row=feed_row=counter_row=post_aa_row=apply_row=0;
    /* Section rebuilds keep the same tab strip; retain hits until repaint. */
    if(page==DISPLAY_CONFIRM || page==DISPLAY_RESTART) {video_tab_bounds_valid=0;video_pending_tab=-1;}
    extern void sub_00079710(void);
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART) {
        guest_call(sub_00079D60_gen,6,text_at(MODE_TEXT_BASE+PC_DISPLAY_MODE_CAPACITY+PC_DISPLAY_ASPECT_COUNT+3," "),VIDEO_TABS_ID,0x400u,0u,SELECT_CB,VIDEO_TABS_DRAW);
        guest_call(sub_00079710,1,0u); /* Original skin's silver divider. */
    }
    if(page==DISPLAY_HOME) {
        guest_call(sub_00071B10,4,1u,bits(3.f),1u,1u);
        window_mode_row=guest_call(sub_00079D60_gen,6,text_at(5,"Window mode"),13u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(6,"Windowed"));
        guest_call(sub_000717D0,1,text_at(20,"Fullscreen"));
        guest_call(sub_00075430,2,window_mode_row,(uint32_t)staged_fullscreen);
        aspect_row=guest_call(sub_00079D60_gen,6,text_at(7,"Aspect ratio"),0u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        for(int i=0;i<PC_DISPLAY_ASPECT_COUNT;i++)
            guest_call(sub_000717D0,1,text_at(MODE_TEXT_BASE+PC_DISPLAY_MODE_CAPACITY+i,"%s",pc_display_aspect_name(i)));
        guest_call(sub_00075430,2,aspect_row,(uint32_t)selected_aspect);
        resolution_row=guest_call(sub_00079D60_gen,6,text_at(1,"Resolution"),1u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        for(int i=0;i<mode_count;i++)
            guest_call(sub_000717D0,1,pc_display_is_auto(modes[i])?text_at(MODE_TEXT_BASE+i,"Auto"):modes[i].width?
                text_at(MODE_TEXT_BASE+i,"%u x %u",modes[i].width,modes[i].height):text_at(MODE_TEXT_BASE+i,"Original"));
        guest_call(sub_00075430,2,resolution_row,(uint32_t)selected_mode);
        rate_row=guest_call(sub_00079D60_gen,6,text_at(9,"Frame rate"),8u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        for(int i=0;i<PC_FRAME_RATE_COUNT;i++)
            guest_call(sub_000717D0,1,text_at(24+i,"%s",pc_frame_rate_label(i)));
        guest_call(sub_00075430,2,rate_row,(uint32_t)staged_rate);
        vsync_row=guest_call(sub_00079D60_gen,6,text_at(VSYNC_TEXT_BASE,"V-Sync"),14u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(VSYNC_TEXT_BASE+1,"Off"));
        guest_call(sub_000717D0,1,text_at(VSYNC_TEXT_BASE+2,"On"));
        guest_call(sub_00075430,2,vsync_row,(uint32_t)staged_vsync);
    } else if(page==DISPLAY_ADVANCED) {
        graphics_labels();
        if(applied_renderer>=0) {
            renderer_row=guest_call(sub_00079D60_gen,6,text_at(RENDERER_TEXT_BASE,"Renderer%s",staged_renderer!=running_renderer?" (Requires restart)":""),109u,0u,0u,0u,0u);
            guest_call(sub_0007D480,2,0x8400u,0u);
            guest_call(sub_000717D0,1,text_at(RENDERER_TEXT_BASE+1,"Vulkan"));
            guest_call(sub_000717D0,1,text_at(RENDERER_TEXT_BASE+2,"OpenGL"));
            guest_call(sub_00075430,2,renderer_row,(uint32_t)staged_renderer);
        }
    } else if(page==DISPLAY_GRAPHICS) {
        graphics_labels();
        texture_row=guest_call(sub_00079D60_gen,6,text_at(2,"Texture style"),7u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(10,"Classic"));
        guest_call(sub_000717D0,1,text_at(11,"Enhanced"));
        guest_call(sub_00075430,2,texture_row,texture_choice);
        post_aa_row=guest_call(sub_00079D60_gen,6,text_at(18,"Post-process anti-aliasing"),11u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(19,"Off"));
        guest_call(sub_000717D0,1,text_at(22,"FXAA"));
        guest_call(sub_000717D0,1,text_at(84,"SMAA"));
        guest_call(sub_00075430,2,post_aa_row,staged_aa);
    } else if(page==DISPLAY_VIEW) {
        guest_call(sub_00071B10,4,1u,bits(.9f),1u,1u);
        fov_label();
        guest_call(sub_00079D60_gen,6,TEXT_ADDRESS(8),2u,0x400u,0u,0u,FOV_DRAW_CB);
        weapon_fov_row=guest_call(sub_00079D60_gen,6,TEXT_ADDRESS(85),12u,0x400u,0u,0u,FOV_DRAW_CB);
        guest_call(sub_00079D60_gen,6,TEXT_ADDRESS(87),15u,0x400u,0u,0u,FOV_DRAW_CB);
        subtitle_row=guest_call(sub_00079D60_gen,6,text_at(12,"Subtitles"),9u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(13,"Off"));
        guest_call(sub_000717D0,1,text_at(14,"On"));
        guest_call(sub_00075430,2,subtitle_row,staged_subtitles);
        PcViewSettings visibility;pc_settings_view_read(&visibility);visibility_shown=visibility;
        uint32_t *rows[]={&hud_row,&watermark_row};
        const char *names[]={"HUD & UI","Version watermark"};
        const int hidden[]={visibility.hide_hud,visibility.hide_watermark};
        for(unsigned i=0;i<2;i++) {
            *rows[i]=guest_call(sub_00079D60_gen,6,text_at(VISIBILITY_TEXT_BASE+i,"%s",names[i]),16u+i,0u,0u,0u,0u);
            guest_call(sub_0007D480,2,0x8400u,0u);
            guest_call(sub_000717D0,1,TEXT_ADDRESS(13));
            guest_call(sub_000717D0,1,TEXT_ADDRESS(14));
            guest_call(sub_00075430,2,*rows[i],(uint32_t)!hidden[i]);
        }
        feed_row=guest_call(sub_00079D60_gen,6,text_at(15,"Kill Feed"),10u,0u,0u,0u,0u);
        guest_call(sub_0007D480,2,0x8400u,0u);
        guest_call(sub_000717D0,1,text_at(16,"Off"));
        guest_call(sub_000717D0,1,text_at(17,"On"));
        guest_call(sub_00075430,2,feed_row,(uint32_t)pc_feed_enabled());
        static const char *const toggle[]={"Off","On"};
        counter_row=graphics_choice(5,"FPS / Ping",toggle,2,pc_counter_enabled());
    } else if(page==DISPLAY_RESTART) {
        small_note(20,"Restart to apply graphics changes.");
        small_note(21,"This leaves the current game.");
        row(0,"Later");row(1,"Restart Now");
    } else { row(0,"Keep changes");row(1,"Revert"); }
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART) {
        /* Body leading balances short pages; footer actions keep native spacing. */
        guest_call(sub_00071B10,4,1u,bits(1.2f),1u,1u);
        /* Keep status below the controls, never between graphics settings. */
        if(page==DISPLAY_GRAPHICS || page==DISPLAY_ADVANCED) {
#if defined(_WIN32) || defined(TSFP_RHI_RENDERER)
            if(*status)small_note(81,status);
#else
            small_note(81,*status?status:"Effects require Vulkan");
#endif
        } else if(*status)small_note(21,status);
        guest_call(sub_00079710,1,0u);
        if(page==DISPLAY_GRAPHICS)
            guest_call(sub_00079D60_gen,6,text_at(85,"Advanced"),108u,0u,0u,SELECT_CB,0u);
        apply_row=guest_call(sub_00079D60_gen,6,text_at(4,"Apply"),3u,0u,0u,SELECT_CB,0u);
        update_apply();
    }
}
static void read_choices(void)
{
    if(page==DISPLAY_CONFIRM || page==DISPLAY_RESTART)return;
    if(renderer_row && WORD_AT(renderer_row+0xc8)<=1u)staged_renderer=(int)WORD_AT(renderer_row+0xc8);
    if(page==DISPLAY_GRAPHICS || page==DISPLAY_ADVANCED)graphics_read_choices();
    counter_read_choice();
    if(hud_row||watermark_row) {
        PcViewSettings before,desired;pc_settings_view_read(&before);desired=before;
        if(hud_row&&WORD_AT(hud_row+0xc8)<=1u&&WORD_AT(hud_row+0xc8)!=(uint32_t)!visibility_shown.hide_hud)
            desired.hide_hud=!WORD_AT(hud_row+0xc8);
        if(watermark_row&&WORD_AT(watermark_row+0xc8)<=1u&&WORD_AT(watermark_row+0xc8)!=(uint32_t)!visibility_shown.hide_watermark)
            desired.hide_watermark=!WORD_AT(watermark_row+0xc8);
        if((desired.hide_hud!=before.hide_hud||desired.hide_watermark!=before.hide_watermark)&&
           !pc_settings_view_save(&desired,status,sizeof status)) {
            desired=before;
        }
        if(hud_row&&WORD_AT(hud_row+0xc8)!=(uint32_t)!desired.hide_hud)
            guest_call(sub_00075430,2,hud_row,(uint32_t)!desired.hide_hud);
        if(watermark_row&&WORD_AT(watermark_row+0xc8)!=(uint32_t)!desired.hide_watermark)
            guest_call(sub_00075430,2,watermark_row,(uint32_t)!desired.hide_watermark);
        visibility_shown=desired;
    }
    if(vsync_row && WORD_AT(vsync_row+0xc8)<=1u)staged_vsync=(int)WORD_AT(vsync_row+0xc8);
    if(window_mode_row && WORD_AT(window_mode_row+0xc8)<=1u)staged_fullscreen=(int)WORD_AT(window_mode_row+0xc8);
    if(resolution_row) {
        unsigned choice=WORD_AT(resolution_row+0xc8);
        if(choice<(unsigned)mode_count) { selected_mode=(int)choice;staged=modes[choice]; }
    }
    if(texture_row && WORD_AT(texture_row+0xc8)<=1u)
        texture_choice=WORD_AT(texture_row+0xc8);
    if(post_aa_row && WORD_AT(post_aa_row+0xc8)<=2u)staged_aa=WORD_AT(post_aa_row+0xc8);
    if(subtitle_row && WORD_AT(subtitle_row+0xc8)<=1u)staged_subtitles=WORD_AT(subtitle_row+0xc8);
    if(feed_row && WORD_AT(feed_row+0xc8)<=1u && (int)WORD_AT(feed_row+0xc8)!=pc_feed_enabled()) {
        if(!pc_feed_set_enabled((int)WORD_AT(feed_row+0xc8))) {
            guest_call(sub_00075430,2,feed_row,(uint32_t)pc_feed_enabled());
            snprintf(status,sizeof status,"Could not save Kill Feed preference.");
        } else pc_feed_clear(&kill_feed);
    }

    if(rate_row && WORD_AT(rate_row+0xc8)<PC_FRAME_RATE_COUNT)
        staged_rate=(int)WORD_AT(rate_row+0xc8);
}
static void build_menu(void)
{
    GuestRegisters r;uint32_t menu=WORD_AT(g_esp+4);
    save_registers(&r);current_menu=menu;
    guest_call(sub_00075B70,5,0xa000u,text_at(0,"%s",page==DISPLAY_CONFIRM?"Keep changes?":page==DISPLAY_RESTART?"Restart game?":"Video Options"),
        bits(page==DISPLAY_CONFIRM?55.f:78.f),0u,BACK_CB);
    guest_call(sub_00071B10,4,1u,bits(1.2f),1u,1u);
    guest_call(sub_00071C50,1,0x26200u);
    SettingsDividerStyle divider=settings_divider_begin(menu);
    labels();guest_call(sub_000771D0,1,menu);settings_divider_end(divider);
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART) {
        int panel_aligned=settings_panel_anchor(menu);
        float y=FLOAT_AT(menu+0x64);
        if(isfinite(y)) {
            if(!video_anchor_ready){video_anchor_y=y;video_anchor_ready=1;}
            WORD_AT(menu+0x64)=bits(panel_aligned?fminf(video_anchor_y,FLOAT_AT(menu+0x64)):video_anchor_y);
        }
    }
    restore_registers(&r);g_esp+=4;
}
static void refresh(int next,int selected)
{
    hud_row=watermark_row=renderer_row=0;
    page=next;vsync_row=weapon_fov_row=resolution_row=aspect_row=texture_row=rate_row=subtitle_row=feed_row=counter_row=post_aa_row=apply_row=0;
    guest_call(sub_00078980,1,current_menu);
    /* Guest rebuild restores old choices by row ID. Reapply every staged value,
     * including the newly filtered resolution list, without committing it. */
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART) {
        if(aspect_row)guest_call(sub_00075430,2,aspect_row,(uint32_t)selected_aspect);
        if(resolution_row)guest_call(sub_00075430,2,resolution_row,(uint32_t)selected_mode);
        if(texture_row)guest_call(sub_00075430,2,texture_row,texture_choice);
        if(post_aa_row)guest_call(sub_00075430,2,post_aa_row,staged_aa);
        if(rate_row)guest_call(sub_00075430,2,rate_row,(uint32_t)staged_rate);
        if(vsync_row)guest_call(sub_00075430,2,vsync_row,(uint32_t)staged_vsync);
        if(subtitle_row)guest_call(sub_00075430,2,subtitle_row,staged_subtitles);
        update_apply();
    }
    guest_call(sub_000770E0,2,current_menu,(uint32_t)selected);
}
static void leave(void)
{
    video_pending_tab=-1;
    guest_call(sub_00079B70,2,parent_menu,previous_menu);
    fprintf(stderr,"[PC-DISPLAY-MENU] Returned to original menu\n");
}
static void revert(void)
{
    if((pc_display_fullscreen()==previous_fullscreen || pc_display_set_fullscreen(previous_fullscreen)) && pc_display_apply(previous)) {
        pc_display_set_fov(previous_fov);staged=previous;staged_fullscreen=previous_fullscreen;deadline=0;
        selected_aspect=pc_display_aspect(previous);if(selected_aspect<0)selected_aspect=0;
        filter_modes();*status=0;
        refresh(apply_page,0);
    } else text_at(0,"Restoring resolution");
}
static void back_callback(void)
{
    GuestRegisters r;save_registers(&r);
    if(page==DISPLAY_RESTART)refresh(apply_page,apply_page==DISPLAY_ADVANCED?2:0);
    else if(page==DISPLAY_ADVANCED) {read_choices();refresh(DISPLAY_GRAPHICS,0);}
    else if(page==DISPLAY_CONFIRM)revert();else {read_choices();leave();}
    restore_registers(&r);g_esp+=4;
}
static void apply_changes(void)
{
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART)apply_page=page;
    int display_changed=!mode_equal(staged,previous) || staged_fov!=previous_fov || staged_weapon_fov!=previous_weapon_fov || staged_crosshair!=previous_crosshair;
    int rate_changed=staged_rate!=applied_rate,display_saved=0,rate_saved=0;
    int restart_changed=graphics_restart_dirty() || staged_renderer!=applied_renderer,graphics_saved=0,aa_saved=0;
    int window_changed=staged_fullscreen!=previous_fullscreen,window_saved=0;
    int vsync_changed=staged_vsync!=applied_vsync,vsync_saved=0;
    int renderer_changed=staged_renderer!=applied_renderer,texture_saved=0;
    TsfpGraphicsOptions previous_graphics=pc_graphics_get();
    /* Resolution is already previewed/confirmed. Persist before publishing
     * FPS/texture changes so a failed save leaves those running values alone. */
    pc_display_set_fov(staged_fov);
    if(staged_weapon_fov!=previous_weapon_fov)pc_display_set_weapon_fov_degrees(staged_weapon_fov);
    pc_display_set_crosshair_size(staged_crosshair);
    if(display_changed) {
        if(!pc_display_save())goto failed;
        display_saved=1;
    }
    if(rate_changed && !pc_frame_rate_save(pc_frame_rate_value(staged_rate)))goto failed;
    rate_saved=rate_changed;
    if(graphics_dirty()) {
        TsfpGraphicsOptions next=pc_graphics_get();
        next.msaa=staged_msaa;next.supersampling=staged_supersampling;
        next.anisotropy=staged_anisotropy;next.ambient_occlusion=staged_ao;next.shader_cache=staged_cache;
        if(!pc_graphics_set(&next))goto failed;
        graphics_saved=1;
    }
    if(window_changed && !pc_display_save_fullscreen(staged_fullscreen))goto failed;
    window_saved=window_changed;
    if(staged_aa!=applied_aa) {
        if(!pc_post_aa_set(staged_aa))goto failed;
        aa_saved=1;
    }
    if(vsync_changed && !pc_vsync_set_enabled(staged_vsync))goto failed;
    vsync_saved=vsync_changed;
    if(texture_choice!=applied_texture && !tsfp_texture_save_4k((int)texture_choice))goto failed;
    texture_saved=texture_choice!=applied_texture;
    if(renderer_changed && !pc_settings_renderer_save(staged_renderer,status,sizeof status))goto failed;
    if(rate_changed)recomp_config_request_native_rate(pc_frame_rate_value(staged_rate));
    if(staged_subtitles!=applied_subtitles) {
        extern void sub_00069640(void);
        uint32_t profile=guest_call(sub_00069640,0);
        WORD_AT(0x007613DCu)=staged_subtitles;
        if(guest_writable(profile,0x134)) {
            WORD_AT(profile+0x130)=staged_subtitles;
            WORD_AT(0x0078AD24u)|=0x10000u; /* Native profile/settings save flag. */
        }
        applied_subtitles=staged_subtitles;
    }
    previous_fullscreen=staged_fullscreen;
    previous=staged;previous_fov=staged_fov;previous_weapon_fov=staged_weapon_fov;previous_weapon_percent=pc_display_weapon_fov_legacy_percent();previous_crosshair=staged_crosshair;applied_rate=staged_rate;applied_texture=texture_choice;
    applied_aa=staged_aa;applied_vsync=staged_vsync;
    deadline=0;*status=0;filter_modes();
    applied_renderer=staged_renderer;
    refresh(restart_changed?DISPLAY_RESTART:apply_page,restart_changed?2:0);
    return;
failed:
    pc_display_set_fov(previous_fov);
    if(previous_weapon_percent)pc_display_set_weapon_fov(previous_weapon_percent);
    else pc_display_set_weapon_fov_degrees(previous_weapon_fov);
    pc_display_set_crosshair_size(previous_crosshair);
    int restored=mode_equal(pc_display_current(),previous) || pc_display_apply(previous);
    int rate_restored=!rate_saved || pc_frame_rate_save(pc_frame_rate_value(applied_rate));
    int graphics_restored=1;
    if(graphics_saved) {
        TsfpGraphicsOptions undo=pc_graphics_get();
        undo.msaa=previous_graphics.msaa;undo.supersampling=previous_graphics.supersampling;
        undo.anisotropy=previous_graphics.anisotropy;undo.ambient_occlusion=previous_graphics.ambient_occlusion;
        undo.shader_cache=previous_graphics.shader_cache;
        graphics_restored=pc_graphics_set(&undo);
    }
    restored=(pc_display_fullscreen()==previous_fullscreen || pc_display_set_fullscreen(previous_fullscreen)) && restored;
    int window_restored=!window_saved || pc_display_save_fullscreen(previous_fullscreen);
    int aa_restored=!aa_saved || pc_post_aa_set(applied_aa);
    int vsync_restored=!vsync_saved || pc_vsync_set_enabled(applied_vsync);
    int texture_restored=!texture_saved || tsfp_texture_save_4k((int)applied_texture);
    int saved_back=texture_restored && vsync_restored && aa_restored && window_restored && (!display_saved || (restored && pc_display_save())) && rate_restored && graphics_restored;
    snprintf(status,sizeof status,saved_back?"Could not save changes. Please try again.":"Could not restore saved display settings.");
    if(!restored) { deadline=GetTickCount64();return; }
    deadline=0;refresh(apply_page,0);
}
static void select_callback(void)
{
    GuestRegisters r;uint32_t menu=WORD_AT(g_esp+4);
    int selected=(int)WORD_AT(menu+0x18c);save_registers(&r);
    fprintf(stderr,"[PC-DISPLAY-MENU] Selected page %d row %d\n",page,selected);
    if(page==DISPLAY_RESTART) {
        if(selected==0)refresh(apply_page,apply_page==DISPLAY_ADVANCED?2:0);
        else if(selected==1 && !(applied_renderer>=0 && applied_renderer!=running_renderer?
                    pc_game_restart_renderer(applied_renderer?"opengl":"vulkan"):pc_game_restart())) {
            snprintf(status,sizeof status,"Could not restart. Please relaunch manually.");
            refresh(apply_page,apply_page==DISPLAY_ADVANCED?2:0);
        }
    } else if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART && selected==VIDEO_TABS_ID) {
        int tab=video_clicked_tab();
        if(tab==-1)tab=(video_tab_index()+1)%3;
        if(tab>=0 && video_tab_page(tab)!=page) {read_choices();refresh(video_tab_page(tab),0);settings_tabs_sound(8);}
    }
    else if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART && selected==3) {
        read_choices();update_apply();
        if(display_dirty()) {
            apply_page=page;
            if(!mode_equal(staged,previous) || staged_fullscreen!=previous_fullscreen) {
                int window_ok=pc_display_fullscreen()==staged_fullscreen || pc_display_set_fullscreen(staged_fullscreen);
                if(window_ok && (mode_equal(staged,previous) || pc_display_preview(staged))) {
                    deadline=GetTickCount64()+15000;refresh(DISPLAY_CONFIRM,1);
                } else {
                    pc_display_set_fullscreen(previous_fullscreen);
                    snprintf(status,sizeof status,"Cannot apply display mode");refresh(apply_page,0);
                }
            } else apply_changes();
        }
    } else if(page==DISPLAY_GRAPHICS && selected==108) {
        read_choices();refresh(DISPLAY_ADVANCED,0);
    } else if(page==DISPLAY_ADVANCED && selected==106) {
        int cleared=pc_graphics_clear_cache();
        text_at(81,cleared<0?"\vs75Could not clear some cache files\vs100":"\vs75Shader cache cleared\vs100");
    } else if(page==DISPLAY_CONFIRM) {
        if(selected==0)apply_changes();else revert();
    }
    restore_registers(&r);g_esp+=4;
}
static void tick_menu(void)
{
    GuestRegisters r;uint32_t menu=WORD_AT(g_esp+4);save_registers(&r);
    read_choices();
    if(page!=DISPLAY_CONFIRM && page!=DISPLAY_RESTART) {
        int direction=settings_tabs_direction(menu);
        if(direction) {
            refresh(video_tab_page((video_tab_index()+(direction<0?2:1))%3),0);
            settings_tabs_sound(8);restore_registers(&r);g_esp+=4;return;
        }
        unsigned actual=(unsigned)tsfp_texture_is_4k();
        if(actual!=applied_texture) {
            if(texture_choice==applied_texture) {
                texture_choice=actual;
                if(texture_row)guest_call(sub_00075430,2,texture_row,actual);
            }
            applied_texture=actual;
        }
        if(aspect_row) {
            unsigned aspect=WORD_AT(aspect_row+0xc8);
            if(aspect<PC_DISPLAY_ASPECT_COUNT && aspect!=(unsigned)selected_aspect) {
                selected_aspect=(int)aspect;filter_modes();refresh(DISPLAY_HOME,0);
            }
        }
        if(page==DISPLAY_VIEW && WORD_AT(menu+0x18c)==15) {
            int *value=&staged_crosshair;
            int minimum=PC_CROSSHAIR_SIZE_MIN,maximum=PC_CROSSHAIR_SIZE_MAX;
            uint32_t buttons=WORD_AT(menu+0xc4);guest_call(sub_00074910,3,menu,0u,1u);
            if((buttons&0x40000u) && *value>minimum)*value-=5;
            else if((buttons&0x80000u) && *value<maximum)*value+=5;
            fov_label();
        }
        if(page==DISPLAY_VIEW && WORD_AT(menu+0x18c)==12) {
            uint32_t buttons=WORD_AT(menu+0xc4);
            guest_call(sub_00074910,3,menu,0u,1u);
            if((buttons&0x40000u) && staged_weapon_fov>PC_FOV_MIN)staged_weapon_fov--;
            else if((buttons&0x80000u) && staged_weapon_fov<PC_FOV_MAX)staged_weapon_fov++;
            fov_label();
        }
        if(page==DISPLAY_VIEW && WORD_AT(menu+0x18c)==2) {
            uint32_t buttons=WORD_AT(menu+0xc4);
            guest_call(sub_00074910,3,menu,0u,1u);
            if((buttons&0x40000u) && staged_fov>PC_FOV_MIN)--staged_fov;
            else if((buttons&0x80000u) && staged_fov<PC_FOV_MAX)++staged_fov;
            fov_label();
        }
        if(WORD_AT(menu+0x18c)==VIDEO_TABS_ID) {
            uint32_t buttons=WORD_AT(menu+0xc4);
            if(buttons&0xc0000u) {
                int next=(video_tab_index()+((buttons&0x40000u)?2:1))%3;
                guest_call(sub_00074910,3,menu,0u,1u);
                refresh(video_tab_page(next),0);
                settings_tabs_sound(8);
            }
        }
        update_apply();
    } else if(page==DISPLAY_CONFIRM) {
        ULONGLONG now=GetTickCount64();
        if(now>=deadline)revert();
        else text_at(0,"Keep changes? %us",(unsigned)((deadline-now+999)/1000));
    }
    restore_registers(&r);g_esp+=4;
}
static int menu_renderer(void)
{
#if defined(_WIN32) || defined(TSFP_RHI_RENDERER)
    extern const char *rhi_backend_name(void);
    return !strcmp(rhi_backend_name(),"opengl");
#else
    return -1;
#endif
}
static void activate(void)
{
    GuestRegisters r; uint32_t source=WORD_AT(g_esp+4);
    save_registers(&r);
    if(!storage) {
        storage=xbox_HeapAlloc(64+TEXT_BYTES*(RENDERER_TEXT_BASE+4),4);
        if(storage) {
            memset((void *)((uintptr_t)storage+g_xbox_mem_offset),0,64+TEXT_BYTES*(RENDERER_TEXT_BASE+4));
            WORD_AT(storage)=BUILD_CB; WORD_AT(storage+4)=TICK_CB;
        }
    }
    if(storage) {
        running_renderer=menu_renderer();
        staged_renderer=applied_renderer=running_renderer>=0?pc_settings_renderer_read(running_renderer):-1;
        staged_fullscreen=previous_fullscreen=pc_display_fullscreen();
        staged=previous=pc_display_current();staged_fov=previous_fov=pc_display_fov();
        staged_weapon_fov=previous_weapon_fov=pc_display_weapon_fov_degrees();previous_weapon_percent=pc_display_weapon_fov_legacy_percent();
        staged_crosshair=previous_crosshair=pc_display_crosshair_size();
        staged_rate=applied_rate=pc_frame_rate_choice(pc_native_rate());
        staged_vsync=applied_vsync=pc_vsync_enabled();
        texture_choice=applied_texture=(unsigned)tsfp_texture_is_4k();*status=0;
        staged_aa=applied_aa=pc_post_aa_get();
        TsfpGraphicsOptions graphics=pc_graphics_get();
        staged_msaa=graphics.msaa;staged_supersampling=graphics.supersampling;
        staged_anisotropy=graphics.anisotropy;staged_ao=graphics.ambient_occlusion;staged_cache=graphics.shader_cache;
        if(!restart_baseline_set) {
            running_msaa=graphics.msaa;running_supersampling=graphics.supersampling;
            restart_baseline_set=1;
        }
        {
            extern void sub_00069640(void);
            uint32_t profile=guest_call(sub_00069640,0);
            staged_subtitles=applied_subtitles=(guest_writable(profile,0x134)?
                WORD_AT(profile+0x130):WORD_AT(0x007613DCu))?1u:0u;
        }
        all_mode_count=pc_display_modes(xbox_D3D8Window(),all_modes,PC_DISPLAY_MODE_CAPACITY);
        selected_aspect=pc_display_aspect(staged);if(selected_aspect<0)selected_aspect=0;filter_modes();
        parent_menu=WORD_AT(source+0x2c); previous_menu=WORD_AT(source+4);
        page=0; apply_page=DISPLAY_HOME;deadline=0;video_tab_bounds_valid=0;video_pending_tab=-1;video_tab_left=1;video_anchor_ready=0;
        settings_tabs_input_reset();settings_tabs_hover_reset();
        fprintf(stderr,"[PC-DISPLAY-MENU] Opened, %d resolutions\n",mode_count);
        guest_call(sub_00079B70,2,parent_menu,storage);
    }
    restore_registers(&r); g_esp+=4;
}
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
extern void sub_001A0A60(void),sub_001A2700(void);
/* Indirect editor callbacks run after the constructor has returned. Give
   those callbacks the same Arcade Custom rules (including custom bot sets),
   with the network mode restored at every callback boundary. */
extern void sub_002C2C20(void),sub_002C0490(void),sub_002C19F0(void);
extern void sub_002C1570(void),sub_002C1490(void);
static void network_bots_build(void) { pc_network_bots_menu(sub_002C2C20); }
static void network_bots_tick(void) { pc_network_bots_menu(sub_002C0490); }
static void network_bots_list(void) { pc_network_bots_menu(sub_002C19F0); }
static void network_bots_list_tick(void) { pc_network_bots_menu(sub_002C1570); }
static void network_bots_item_draw(void) { pc_network_bots_menu(sub_002C1490); }
static void system_link_enable(void)
{
    pc_online_disconnect();
#ifdef _WIN32
    _putenv_s("TSFP_ONLINE_CONFIG",""); _putenv_s("TSFP_NETWORK","1");
#else
    unsetenv("TSFP_ONLINE_CONFIG"); setenv("TSFP_NETWORK","1",1);
#endif
    pc_network_enable_lan();
    multiplayer_profiles_capture();
    fprintf(stderr,"[PC-NET] System Link selected; enabling LAN transport\n");
}
static void system_link_select(void)
{
    const uint32_t row=WORD_AT(g_esp+4);
    /* The original row callback tail-calls the browser directly on event 8,
       bypassing the indirect lookup for 1A0A60. Activate before that tail call;
       focus/draw events must leave an existing Online connection alone. */
    if(guest_writable(row,0x190u) && WORD_AT(row+0x18cu)==8u) system_link_enable();
    sub_001A2700();
}
static void system_link_activate(void)
{
    GuestRegisters r; save_registers(&r);
    system_link_enable();
    guest_call(sub_001A0A60,0);
    restore_registers(&r); g_esp+=4;
}
static void online_activate(void)
{
    if(!getenv("TSFP_ONLINE_TEST_COMMAND")) {
        GuestRegisters saved;save_registers(&saved);
        native_multiplayer_open(WORD_AT(g_esp+4u));restore_registers(&saved);g_esp+=4u;return;
    }
    /* Let the title present the notice before entering the companion wait. */
    online_opening_pending=1;online_opening_frames=0;g_esp+=4;
}
static void online_opening_tick(void)
{
    native_multiplayer_tick();
    if(!online_opening_pending || online_opening_frames<2)return;
    online_opening_pending=0;
    GuestRegisters r;save_registers(&r);
    if(pc_online_connect()) {multiplayer_profiles_capture();guest_call(sub_001A0A60,0);}
    restore_registers(&r);
}
#else
static void online_opening_tick(void) {}
#endif
#include "pc_multiplayer_menu.inc"
#define pc_multiplayer_exit_menu multiplayer_exit_menu_original
#include "pc_multiplayer_exit.inc"
#undef pc_multiplayer_exit_menu
void pc_multiplayer_exit_menu(void (*original)(void))
{
    uint32_t frame=g_esp,descriptor=WORD_AT(frame+8u);
    uint32_t target=pause_settings_return(WORD_AT(frame+4u),descriptor);
    WORD_AT(frame+8u)=target;
    multiplayer_exit_menu_original(original);
    WORD_AT(frame+8u)=descriptor;
}
#include "pc_arcade_join_guest.inc"
#include "pc_arcade_migration_guest.inc"
#include "pc_story_menu.inc"
#include "pc_story_lobby.inc"
#include "pc_story_browser.inc"
#include "pc_story_load.inc"

extern void sub_00079710(void);
static int controls_frame(uint32_t menu,const char *subtitle);
static void controls_leave(void);
static void controls_players_open(uint32_t menu);
static void controls_players_back(void);
#include "pc_keyboard_menu.inc"
#include "pc_controls_menu.inc"
#include "pc_storage_menu.inc"
#include "pc_unlock_menu.inc"

void (*pc_display_menu_lookup(uint32_t address))(void)
{
    void (*native_online_handler)(void)=native_multiplayer_lookup(address);
    if(native_online_handler)return native_online_handler;
    void (*multiplayer_handler)(void)=multiplayer_exit_lookup(address);
    if(multiplayer_handler) return multiplayer_handler;
    if(address==0x000402D0u)return keycap_alternate_glyph;
    /* HUD callbacks stop on results/loading screens. Reset before a rematch
       reuses the same actor pool and level; pause keeps active phase seven. */
    if(kill_feed.ready && WORD_AT(0x007DE30Cu)!=7u) {
        pc_feed_clear(&kill_feed);memset(&feed_attribution,0,sizeof feed_attribution);
    }
    void (*story_entry_handler)(void)=story_menu_lookup(address);
    if(story_entry_handler) return story_entry_handler;
#ifdef _WIN32
    void (*story_back_handler)(void)=story_online_back_lookup(address);
    if(story_back_handler) return story_back_handler;
    if(story_network_session() && WORD_AT(0x79094cu)==106u && address>=0x2b0000u && address<0x300000u && getenv("TSFP_STORY_TRACE")) {
        static uint32_t observed[64];static unsigned count;
        unsigned i;for(i=0;i<count && observed[i]!=address;i++) {}
        if(i==count && count<64u) {
            observed[count++]=address;
            fprintf(stderr,"[PC-STORY-REWARD-CALL] address=%08X caller=%08X role=%u pending=%u\n",
                address,guest_writable(g_esp,4u)?WORD_AT(g_esp):0u,WORD_AT(0x76b140u),story_pending_stage);
        }
    }
    if(address==0x002EBE60u && story_restart_session()) return story_leave_confirm;
    if(address==0x002EB0A0u) return story_rewards_continue;
    if(address==0x002CBBA0u) return story_rewards_build;
    if(address==0x002CBAF0u) return story_rewards_page;
    if(address==0x002CBB60u) return story_rewards_tick;
    void (*story_callback)(void)=story_lobby_lookup(address);
    if(story_callback) return story_callback;
#endif

    if(address==0x002D9390u)return display_highlight_draw;
    if(address==0x002C3E20u)return audio_options_build;
    if(address==0x002CBFC0u)return settings_build;
    switch(address) {
    case DEVELOPER_MATCH_CHANGE:return developer_match_change;
    case 0x002CBE10u:return audio_frontend_open;
    case 0x002EC1F0u:return audio_pause_open;
    case 0x002C3720u:return audio_font_menu(WORD_AT(g_esp+4))?audio_options_tick:NULL;
    case 0x002C3D30u:return audio_font_menu(WORD_AT(g_esp+4))?audio_options_back:NULL;
    case 0x002C3AC0u:return audio_font_menu(WORD_AT(g_esp+4))?audio_options_accept:NULL;
    case 0x002C3BF0u:return audio_font_menu(WORD_AT(g_esp+4))?audio_options_cancel:NULL;
    case AUDIO_VOLUME_DRAW:return audio_volume_draw;
    case AUDIO_TABS_DRAW:return audio_tabs_draw;
    case AUDIO_TABS_SELECT:return audio_tabs_select;
    case AUDIO_BETA_CHANGE:return audio_beta_change;
    case AUDIO_MIX_DRAW:return audio_mix_draw;
    case AUDIO_MIX_CHANGE:return audio_mix_change;
    case AUDIO_LISTENING_CHANGE:return audio_listening_change;
    case 0x002D08C0u:return uc_extras_build;
    case UC_OPEN:return uc_open;
    case UC_BUILD:return uc_build;
    case UC_TICK:return uc_tick;
    case UC_DEVELOPER_TICK:return uc_developer_tick;
    case UC_DEVELOPER_OPEN:return uc_developer_open;
    case UC_DEVELOPER_BUILD:return uc_developer_build;
    case UC_DEVELOPER_BACK:return uc_developer_back;
    case UC_BACK:return uc_back;
    case 0x00192770u:return sd_profile_tick;
    case SD_SELECT:return sd_select;
    case SD_DRAW:return sd_draw;
    case 0x002CBE50u:return controls_open;
    case 0x002EC1A0u:return controls_open;
    case 0x002EA8E0u:return controls_build;
    case 0x002EAB30u:return controls_tick;
    case 0x002E9FC0u:return controls_font_menu(WORD_AT(g_esp+4u))?controls_back:NULL;
    case 0x002CBE00u:case 0x002E9E50u:return controls_font_menu(WORD_AT(g_esp+4u))?controls_accept:NULL;
    case 0x002D0970u:case 0x002E9EA0u:return controls_font_menu(WORD_AT(g_esp+4u))?controls_cancel:NULL;
    case 0x002EA210u:return controls_font_menu(WORD_AT(g_esp+4u))?controls_customize:NULL;
    case CONTROLS_TABS_DRAW:return controls_tabs_draw;
    case CONTROLS_TABS_SELECT:return controls_tabs_select;
    case KB_OPEN:return controls_open_keyboard;
    case KB_BUILD:return kb_build;
    case KB_TICK:return kb_tick;
    case KB_SELECT:return kb_select;
    case KB_BACK:return kb_back;
    case KB_DRAW:return kb_draw;
    case PC_DISPLAY_MENU_CALLBACK: return activate;
    case VIDEO_TABS_DRAW: return video_tabs_draw;
    case BUILD_CB: return build_menu;
    case TICK_CB: return tick_menu;
    case SELECT_CB: return select_callback;
    case BACK_CB: return back_callback;
    case FOV_DRAW_CB: return fov_draw;
#if defined(_WIN32) || defined(TSFP_NATIVE_DISPLAY)
    case QUIT_OPEN_CB: return quit_open;
    case QUIT_BUILD_CB: return quit_build;
    case QUIT_SELECT_CB: return quit_select;
    case QUIT_BACK_CB: return quit_back;
#endif
    case PAUSE_SETTINGS_OPEN: return pause_settings_open;
    case PAUSE_SETTINGS_BUILD: return pause_settings_build;
    case PAUSE_SETTINGS_BACK: return pause_settings_back;
#if defined(_WIN32) || defined(TSFP_NATIVE_NETWORK)
    case 0x1200du: return online_activate;
    case 0x002C2C20u: return network_bots_build;
    case 0x002C0490u: return network_bots_tick;
    case 0x002C19F0u: return network_bots_list;
    case 0x002C1570u: return network_bots_list_tick;
    case 0x002C1490u: return network_bots_item_draw;
    /* Any remaining indirect reference to the retired Live entry uses Online. */
    case 0x001CC050u: return online_activate;
    case 0x001A2700u: return system_link_select;
    /* Retain the explicit browser entry too. Online deliberately calls its
       generated body directly after configuring the bridge. */
    case 0x001A0A60u: return system_link_activate;
#endif
    default: return NULL;
    }
}

#include "pc_graphics_world.inc"
#include "pc_developer_guest.inc"

#include "pc_developer_lobby_guest.inc"

#include "pc_video_sidebar.inc"
