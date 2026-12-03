/* US 45410066 custom menu sliders. Share capture, hit testing and drag
 * ownership, while each setting retains its original draft/commit behavior. */
extern void sub_00045C60(void),sub_00021780(void);
extern void sub_00045390(void),sub_00045820(void);
/* Preserve the original 0..1 values and 0.05 adjustment; add ten faster steps. */
#define MENU_CONTROLLER_SPEED_MAX 1.5f
#define MENU_CONTROLLER_SPEED_STEPS 30u
static void menu_controller_speed_set(unsigned player,float value)
{
    if(player>=4 || !isfinite(value))return;
    uint32_t address=0x007BA3DCu+player*0x1E0u;
    value=fminf(MENU_CONTROLLER_SPEED_MAX,fmaxf(0.f,value));
    if(FLOAT_AT(address)==value)return;
    FLOAT_AT(address)=value;
    /* Native draft only: Accept/Cancel and profile saving stay authoritative. */
    if(WORD_AT(0x007BA16Cu) && guest_writable(WORD_AT(0x007BA178u),12)) {
        uint32_t preview=WORD_AT(WORD_AT(0x007BA178u)+8),sp=g_esp;
        g_esp-=0x30;
        guest_call(sub_00045390,1,g_esp);
        WORD_AT(g_esp)=preview;
        guest_call(sub_00045820,1,g_esp);
        g_esp=sp;
    }
}
/* The original tick still owns row updates, repeat/consumed input and slower
 * adjustments. It leaves right presses at >=1 unchanged; extend just that
 * boundary after it has processed input. Left already works above 1. */
static void menu_controller_speed_tick(uint32_t menu,void (*original)(void))
{
    unsigned player=WORD_AT(0x007BA9E0u);
    int selected=guest_writable(menu,0x190) && WORD_AT(menu+0x18c)==9 && player<4;
    uint32_t address=selected?0x007BA3DCu+player*0x1E0u:0;
    float before=selected?FLOAT_AT(address):0.f;
    guest_call(original,1,menu);
    if(selected && WORD_AT(menu+0x18c)==9 && WORD_AT(0x007BA9E0u)==player &&
       before>=1.f && before<MENU_CONTROLLER_SPEED_MAX && FLOAT_AT(address)==before &&
       (WORD_AT(menu+0xc4)&0xc0000u)==0x80000u)
        menu_controller_speed_set(player,before+.05f);
}
typedef struct MenuSliderTrack {
    uint32_t menu,descriptor,item,id,player;
    float x,y,w,h;
    unsigned sw,sh;
    uint64_t time;
} MenuSliderTrack;
enum { MENU_MUSIC, MENU_SOUND, MENU_SENSITIVITY, MENU_FOV, MENU_KEYBOARD_SENSITIVITY, MENU_WEAPON_FOV, MENU_CROSSHAIR_SIZE, MENU_AUDIO_MIX, MENU_CHAT_SIZE=MENU_AUDIO_MIX+6, MENU_CHAT_OPACITY, MENU_SLIDER_COUNT };
static MenuSliderTrack menu_slider_tracks[MENU_SLIDER_COUNT];
static uint32_t menu_slider_drag;
static MenuSliderTrack menu_slider_owner;

/* Capture the drawn bar, not the label or guessed row bounds. */
static void menu_slider_capture(unsigned kind,uint32_t menu,uint32_t item,
    float x,float y,float w,float h)
{
    MenuSliderTrack *t=&menu_slider_tracks[kind];
    memset(t,0,sizeof *t);
    if(!guest_writable(menu,0x23c) || !guest_writable(item,0x10c) ||
       WORD_AT(item+0x88)!=menu || !isfinite(x) || !isfinite(y) ||
       !isfinite(w) || !isfinite(h) || fabsf(x)>100000 || fabsf(y)>100000 ||
       w<=0 || h<=0 || w>100000 || h>100000) return;
    t->menu=menu;t->descriptor=WORD_AT(menu+4);t->item=item;t->id=WORD_AT(item+0x14);
    t->player=WORD_AT(0x007BA9E0u);
    t->x=x;t->y=y;t->w=w;t->h=h;
    d3d8_display_output_shape(WORD_AT(0x004E8CF0u),WORD_AT(0x004E8CF4u),&t->sw,&t->sh);
    t->time=GetTickCount64();
}

/* Audio painters use these exact integer offsets in both menu layouts. */
void pc_display_menu_audio_draw(void (*original)(void),int compact)
{
    uint32_t menu=WORD_AT(g_esp+4),item=WORD_AT(g_esp+8),rect=WORD_AT(g_esp+12);
    if(guest_writable(item,0x10c) && guest_writable(rect,16)) {
        uint32_t id=WORD_AT(item+0x14);
        if(id==1 || id==3) {
            float left=FLOAT_AT(rect),top=FLOAT_AT(rect+4);
            float right=FLOAT_AT(rect+8),bottom=FLOAT_AT(rect+12);
            memset(&menu_slider_tracks[id==3],0,sizeof(MenuSliderTrack));
            if(isfinite(left) && isfinite(top) && isfinite(right) && isfinite(bottom) &&
               fabsf(left)<100000 && fabsf(top)<100000 && fabsf(right)<100000 && fabsf(bottom)<100000 &&
               right-left>65 && bottom>top)
                menu_slider_capture(id==3,menu,item,(float)(int)(left+45.f),
                    (float)(int)(top+(bottom-top)*(compact?.65f:.5f)),
                    (float)(int)(right-left-65.f),compact?10.f:20.f);
        }
    }
    original();
}

/* Sensitivity width depends on translated label/font metrics. Capture its
 * actual call to the shared bar painter within this narrowly scoped wrapper.
 * Other callers (including the MapMaker capacity meter) stay display-only. */
static uint32_t menu_slider_draw_menu,menu_slider_draw_item;
static float menu_slider_draw_bounds[4];
static int menu_slider_draw_bounds_valid;
void pc_display_menu_sensitivity_draw(void (*original)(void))
{
    uint32_t previous_menu=menu_slider_draw_menu,previous_item=menu_slider_draw_item;
    float previous_bounds[4];memcpy(previous_bounds,menu_slider_draw_bounds,sizeof previous_bounds);
    int previous_valid=menu_slider_draw_bounds_valid;
    uint32_t rect=WORD_AT(g_esp+12);menu_slider_draw_bounds_valid=guest_writable(rect,16);
    if(menu_slider_draw_bounds_valid)memcpy(menu_slider_draw_bounds,(void *)(g_xbox_mem_offset+rect),sizeof menu_slider_draw_bounds);
    menu_slider_draw_menu=WORD_AT(g_esp+4);menu_slider_draw_item=WORD_AT(g_esp+8);
    memset(&menu_slider_tracks[MENU_SENSITIVITY],0,sizeof(MenuSliderTrack));
    original();
    menu_slider_draw_menu=previous_menu;menu_slider_draw_item=previous_item;
    memcpy(menu_slider_draw_bounds,previous_bounds,sizeof previous_bounds);menu_slider_draw_bounds_valid=previous_valid;
}
void pc_display_menu_slider_bar(void (*original)(void))
{
    uint32_t frame=g_esp,saved_y=WORD_AT(frame+12),saved_value=WORD_AT(frame+4);int centered=0,controller=0;
    if(menu_slider_draw_menu && WORD_AT(g_esp)==0x002EA3E0u &&
       guest_writable(menu_slider_draw_item,0x10c) &&
       WORD_AT(menu_slider_draw_item+0x14)==9 && WORD_AT(0x007BA9E0u)<4) {
        controller=1;FLOAT_AT(frame+4)=fminf(1.f,fmaxf(0.f,FLOAT_AT(frame+4)/MENU_CONTROLLER_SPEED_MAX));
        if(controls_font_menu(menu_slider_draw_menu) && menu_slider_draw_bounds_valid &&
           isfinite(menu_slider_draw_bounds[1]) && isfinite(menu_slider_draw_bounds[3])) {
            centered=1;WORD_AT(frame+12)=(uint32_t)(int)((menu_slider_draw_bounds[1]+menu_slider_draw_bounds[3]-
                                            (float)(int32_t)WORD_AT(frame+20))*.5f);
        }
        menu_slider_capture(MENU_SENSITIVITY,menu_slider_draw_menu,menu_slider_draw_item,
            (float)(int32_t)WORD_AT(g_esp+8),(float)(int32_t)WORD_AT(g_esp+12),
            (float)(int32_t)WORD_AT(g_esp+16),(float)(int32_t)WORD_AT(g_esp+20));
    }
    original();if(centered)WORD_AT(frame+12)=saved_y;
    if(controller)WORD_AT(frame+4)=saved_value;
}
static void menu_slider_fov_pointer(float x,float left,float width);
static void menu_slider_weapon_fov_pointer(float x,float left,float width);
static void menu_slider_crosshair_pointer(float x,float left,float width);
static void menu_slider_keyboard_pointer(float x,float left,float width);
static void menu_slider_audio_mix_pointer(unsigned index,float x,float left,float width);
static void menu_slider_chat_pointer(unsigned option,float x,float left,float width);
static void menu_slider_set(const MenuSliderTrack *track,unsigned kind,float x)
{
    if(kind==MENU_CHAT_SIZE || kind==MENU_CHAT_OPACITY) {
        menu_slider_chat_pointer(kind-MENU_CHAT_SIZE,x,track->x,track->w);
    } else if(kind>=MENU_AUDIO_MIX && kind<MENU_AUDIO_MIX+6) {
        menu_slider_audio_mix_pointer(kind-MENU_AUDIO_MIX,x,track->x,track->w);
    } else if(kind==MENU_KEYBOARD_SENSITIVITY) {
        menu_slider_keyboard_pointer(x,track->x,track->w);
    } else if(kind==MENU_CROSSHAIR_SIZE) {
        menu_slider_crosshair_pointer(x,track->x,track->w);
    } else if(kind==MENU_WEAPON_FOV) {
        menu_slider_weapon_fov_pointer(x,track->x,track->w);
    } else if(kind==MENU_FOV) {
        menu_slider_fov_pointer(x,track->x,track->w);
    } else if(kind==MENU_SENSITIVITY) {
        float value=(float)pc_menu_slider_value(x,track->x,track->w,MENU_CONTROLLER_SPEED_STEPS)*.05f;
        menu_controller_speed_set(track->player,value);
    } else {
        unsigned value=pc_menu_slider_value(x,track->x,track->w,16);
        uint32_t volume=kind==MENU_MUSIC?0x005236BCu:0x005236C0u;
        if(WORD_AT(volume)!=value) {
            WORD_AT(volume)=value;
            if(kind==MENU_MUSIC) guest_call(sub_00045C60,0);
            if(WORD_AT(0x007BA16Cu) && guest_writable(WORD_AT(0x007BA178u),12))
                guest_call(sub_00021780,1,WORD_AT(WORD_AT(0x007BA178u)+8));
        }
    }
}

static int menu_slider_track_active(const MenuSliderTrack *t,uint32_t menu,unsigned sw,unsigned sh)
{
    return t->menu==menu && t->descriptor==WORD_AT(menu+4) &&
        t->player==WORD_AT(0x007BA9E0u) &&
        t->sw==sw && t->sh==sh && GetTickCount64()-t->time<=100 &&
        guest_writable(t->item,0x10c) && WORD_AT(t->item+0x88)==menu &&
        WORD_AT(t->item+0x14)==t->id &&
        !(WORD_AT(t->item+0x28)&5u) && t->w>0 && t->h>0;
}

static int menu_slider_pointer(uint32_t menu,PcMenuPointer p,unsigned actions,
    float x,float y,unsigned sw,unsigned sh)
{
    MenuSliderTrack *track=NULL;
    if(!p.left || p.right || menu_mouse.blocked) menu_slider_drag=0;
    for(unsigned i=0;i<MENU_SLIDER_COUNT;i++) {
        MenuSliderTrack *t=&menu_slider_tracks[i];
        if(!menu_slider_track_active(t,menu,sw,sh)) continue;
        if(menu_slider_drag==t->item && menu_slider_owner.menu==t->menu &&
           menu_slider_owner.descriptor==t->descriptor && menu_slider_owner.id==t->id &&
           menu_slider_owner.player==t->player && menu_slider_owner.sw==sw &&
           menu_slider_owner.sh==sh) {track=t;break;}
        if((actions&2) && !p.right &&
           x>=t->x && x<=t->x+t->w && y>=t->y && y<t->y+t->h &&
           x>=FLOAT_AT(menu+0xe4) && x<FLOAT_AT(menu+0xec) &&
           y>=FLOAT_AT(menu+0xe8) && y<FLOAT_AT(menu+0xf0)) {
            menu_slider_drag=t->item;menu_slider_owner=*t;track=t;break;
        }
    }
    if(!track) {menu_slider_drag=0;return 0;}
    /* Capture lasts only while held in this active menu. Moving over labels,
     * the other slider or footer cannot retarget it or synthesize Confirm. */
    menu_mouse.mouse_navigation=1;
    menu_mouse.wheel_pending=0;menu_mouse.scrolling=0;
    WORD_AT(menu+0xc4)&=~0x001F001Fu;
    WORD_AT(menu+0xc8)&=~0x1Fu;
    if(WORD_AT(menu+0x198)!=track->item) guest_call(sub_00076EF0,2,menu,track->item);
    if((actions&2) && (track-menu_slider_tracks==MENU_FOV || track-menu_slider_tracks==MENU_WEAPON_FOV || track-menu_slider_tracks==MENU_CROSSHAIR_SIZE))
        menu_video_click_sound(menu,track->item);
    menu_slider_set(track,(unsigned)(track-menu_slider_tracks),x);
    return 1;
}
