/* US MapMaker keyboard shortcut panel and its per-button fallback. The panel
 * replaces30B480's controller layout;81980/30AEA0 supplies fallback key faces
 * if that panel cannot be prepared. Both use the existing prompt bindings. */
static uint32_t mapmaker_prompt_storage;
static uint32_t mapmaker_panel_storage;

/* 30CF60 paints the console pointer using81C60 at these two sites. Keep its
 * coordinate readout and all hit testing; omit just the duplicate pointer art
 * while the desktop mouse is enabled and owns the prompts. */
void pc_display_mapmaker_cursor_sprite(void (*original)(void))
{
    uint32_t caller=guest_writable(g_esp,4)?WORD_AT(g_esp):0;
    if(WORD_AT(0x0079094Cu)==102u && pc_prompts_keyboard_active() &&
       (caller==0x0030D033u || caller==0x0030D079u)) {
        double sensitivity;int enabled,inverted;
        pc_controls_get_mouse(&sensitivity,&enabled,&inverted);
        if(enabled){g_esp+=4u;return;}
    }
    original();
}

/* 30B280 puts the Help quad at the middle row/column's button origin,
 * but centers it using the old half-spacing size. Match the supplied 24x22
 * button cells instead. The original painter uses these same bounds for
 * both the texture and 711F0 hit testing. Restore caller-owned arguments. */
void pc_display_mapmaker_help(void (*original)(void))
{
    uint32_t frame=g_esp,editor=WORD_AT(0x007844A8u);
    if(!guest_writable(frame,20) || WORD_AT(frame)!=0x0030B329u ||
       WORD_AT(0x0079094Cu)!=102u || pc_prompts_keyboard_active() ||
       !guest_writable(editor,0x22c) || WORD_AT(editor+0x228u)!=0u) {original();return;}
    uint32_t saved[4];float rect[4];
    for(unsigned i=0;i<4;i++){saved[i]=WORD_AT(frame+4u+i*4u);memcpy(&rect[i],&saved[i],4);}
    float w=rect[2]-rect[0],h=rect[3]-rect[1];
    if(!isfinite(rect[0]) || !isfinite(rect[1]) || !isfinite(w) || !isfinite(h) ||
       w<=0.f || h<=0.f || w>64.f || h>48.f) {original();return;}
    float dx=12.f-w*.5f,dy=11.f-h*.5f;
    for(unsigned i=0;i<4;i++)FLOAT_AT(frame+4u+i*4u)=rect[i]+(i%2?dy:dx);
    original();
    for(unsigned i=0;i<4;i++)WORD_AT(frame+4u+i*4u)=saved[i];
}

static void mapmaker_panel_text(uint32_t text,float x,float y,float width,float height,uint32_t colour)
{
    extern void sub_0003F8D0(void),sub_0003FCF0(void),sub_00041DC0(void);
    uint32_t sx=WORD_AT(0x007E7270u),sy=WORD_AT(0x007E7280u);
    guest_call(sub_0003FCF0,4,mapmaker_panel_storage,mapmaker_panel_storage+4u,text,0u);
    float w=FLOAT_AT(mapmaker_panel_storage),h=FLOAT_AT(mapmaker_panel_storage+4u);
    float fit=pc_ui_caption_fit(width,height,w,h);
    guest_call(sub_00022FF0,0);
    FLOAT_AT(0x007E7270u)*=fit;FLOAT_AT(0x007E7280u)*=fit;
    guest_call(sub_0003F8D0,0);
    y=pc_ui_caption_y(y,height,h*fit,settings_row_text_top(text));
    guest_call(sub_00041DC0,4,bits(x),bits(y),text,colour);
    guest_call(sub_00022FF0,0);
    WORD_AT(0x007E7270u)=sx;WORD_AT(0x007E7280u)=sy;
    guest_call(sub_0003F8D0,0);
}
static void mapmaker_panel_mouse(uint32_t text,int key,float x,float y,float width,uint32_t colour)
{
    float inset=0.f;
#if TSFP_INPUT_ICONS
    int icon=input_icon_id(key);
    if(icon>=0) {
        PcKeycapCap cap;memset(&cap,0,sizeof cap);
        cap.x=(int)floorf(x);cap.y=(int)floorf(y);cap.r=cap.x+18;cap.b=cap.y+16;
        cap.colour=colour;cap.styled=1;cap.icon=icon;
        /* The shared painter compensates for transparent PNG margins. Bound
         * both dimensions so that compensation cannot cross the row gap. */
        float cell_height=input_icon_cell_height,cell_width=input_icon_cell_width;
        input_icon_cell_height=14.f;input_icon_cell_width=14.f;
        input_icon_paint(&cap);
        input_icon_cell_height=cell_height;input_icon_cell_width=cell_width;
        inset=26.f;
    }
#else
    (void)key;
#endif
    mapmaker_panel_text(text,x+inset,y,width-inset,14.f,colour);
}
/* Replace the whole controller hint painter, rather than moving individual
 * key faces inside its diamond. Menu descriptors still own action eligibility
 * and localized captions. The ordinary Controls menu remains available. */
void pc_display_mapmaker_shortcuts(void (*original)(void))
{
    uint32_t frame=g_esp;
    if(!guest_writable(frame,4) || WORD_AT(0x0079094Cu)!=102u) {original();return;}
    /* 30B480 takes no arguments. Frame+4 is a caller local, not a menu.
     * Controller hints use774B0's nearest type1 owner. Keyboard help needs
     *77470's actual leaf, including type0 tile pickers and sky dropdowns. */
    extern void sub_000774B0(void),sub_00077470(void);
    GuestRegisters owner_registers;save_registers(&owner_registers);
    int keyboard_input=pc_prompts_keyboard_active();
    uint32_t player=WORD_AT(0x007BA9E0u),menu=0;
    if(keyboard_input && player<4u)
        menu=guest_call(sub_00077470,1,WORD_AT(0x007BA26Cu+player*0x1E0u));
    else if(!keyboard_input)menu=guest_call(sub_000774B0,0);
    restore_registers(&owner_registers);
    if(!guest_writable(menu,0x23c) || (WORD_AT(menu+0x218u)&0x10u)) {original();return;}
    if(!pc_prompts_keyboard_active()) {
        uint32_t editor=WORD_AT(0x007844A8u),width=WORD_AT(0x004E8CF0u);
        float x=FLOAT_AT(0x007BA038u),y=FLOAT_AT(0x007BA188u);
        if(width<640 || width>5120 || !guest_writable(editor,0x22c) || WORD_AT(editor+0x228u)!=0u ||
           !isfinite(x) || !isfinite(y) || x<=0.f || y<=0.f || x>64.f || y>48.f) {original();return;}
        uint32_t ox=WORD_AT(0x007BA180u),oy=WORD_AT(0x007BA184u);
        GuestRegisters saved;save_registers(&saved);
        guest_call(sub_00022FF0,0);restore_registers(&saved);
        /* 30B480's full diamond uses the92-X-unit caption boundary and
         * a71-Y-unit top. Scope its shared origin so labels, imported art,
         * question-mark hit testing and help all move as one native group. */
        FLOAT_AT(0x007BA180u)=(float)width-12.f-92.f*x;
        FLOAT_AT(0x007BA184u)=462.f-(71.f*y+2.f*(int)(y*(36.f/7.f))+40.f);
        original();save_registers(&saved);
        guest_call(sub_00022FF0,0);
        WORD_AT(0x007BA180u)=ox;WORD_AT(0x007BA184u)=oy;
        restore_registers(&saved);return;
    }
    if(!mapmaker_panel_storage)mapmaker_panel_storage=xbox_HeapAlloc(4096,4);
    if(!guest_writable(mapmaker_panel_storage,4096)) {original();return;}
    GuestRegisters saved;save_registers(&saved);
    uint32_t editor=WORD_AT(0x007844A8u);
    /* The original question-mark hover owns bit200. It has no hit region in
     * this view; clear a hover left behind when switching from controller. */
    if(guest_writable(editor,0x23c))WORD_AT(editor+0x238u)&=~0x200u;
    extern void sub_0003FA10(void),sub_0001A2E0(void);
    int root=!WORD_AT(menu+0x178u) && !WORD_AT(menu+0x170u);
    unsigned count=0;char primary[256]={0};
    uint32_t colours[4],primary_colour=0x7f7f7f7fu;
    /* Native menu action IDs: A, B, X, Y; text tokens: 2,1,4,3. */
    static const char tokens[]={'2','1','4','3'};
    for(unsigned button=0;button<4;button++)for(unsigned slot=0;slot<4;slot++) {
        uint32_t entry=menu+0x128u+slot*16u;
        uint32_t action=WORD_AT(entry);
        /* Root zoom invalidates the first (Select) action ID while retaining
         * its caption. Show that authored caption as disabled; never enable
         * the native action or borrow a caption from another menu. */
        int suspended=root && slot==0u && action==UINT32_MAX;
        if(suspended)action=0u;
        if(action!=button || (!root && WORD_AT(entry+8u)!=0u) || !WORD_AT(entry+4u))continue;
        uint32_t colour=suspended || WORD_AT(entry+8u)?0x5f5f5f3fu:0x7f7f7f7fu;
        /* Footer captions are already resolved guest strings, not language
         * table IDs. Passing their addresses through3D7B0 indexes past it. */
        uint32_t caption=WORD_AT(entry+4u);
        if(!guest_writable(caption,192))continue;
        const char *source=(const char *)(g_xbox_mem_offset+(uintptr_t)caption);
        const char *end=memchr(source,0,192);if(!end)continue;
        if(button==0){snprintf(primary,sizeof primary,"Left click: %.*s",(int)(end-source),source);primary_colour=colour;}
        char raw[256],label[512];
        snprintf(raw,sizeof raw,"\v%c  %.*s",tokens[button],(int)(end-source),source);
        if(!pc_prompts_rewrite(raw,label,sizeof label))continue;
        uint32_t text=mapmaker_panel_storage+16u+count*512u;
        memcpy((void *)(g_xbox_mem_offset+(uintptr_t)text),label,strlen(label)+1);
        colours[count]=colour;count++;break;
    }
    unsigned width=WORD_AT(0x004E8CF0u);
    if(width<320 || width>5120) {restore_registers(&saved);original();return;}
    int three_d=root && guest_writable(editor,0x260) && (WORD_AT(editor+0x25cu)&0x02000000u);
    unsigned mouse_count=three_d?0u:(primary[0]?1u:0u)+(root?2u:1u);
    float panel_bottom=448.f;
    float height=24.f+20.f*count+(mouse_count?20.f*mouse_count+24.f:0.f),y=panel_bottom-height;
    float panel_width=224.f,x=(float)width-panel_width-12.f;
    /* A dropdown's own rectangle need not cover its pause-menu parent. Test
     * the complete live chain, not just the leaf. If neither corner is free,
     * leave help hidden until the dialog closes rather than covering controls. */
    if(!root) {
        int placed=0;
        for(unsigned corner=0;corner<2 && !placed;corner++) {
            float candidate=corner?12.f:x;int blocked=0;
            uint32_t owner=menu;
            for(unsigned depth=0;owner && depth<16;depth++) {
                if(!guest_writable(owner,0x23c)){blocked=1;break;}
                float left=FLOAT_AT(owner+0xa8u),right=left+FLOAT_AT(owner+0xb0u);
                float top=FLOAT_AT(owner+0xacu),bottom=top+FLOAT_AT(owner+0xb4u);
                if(isfinite(left) && isfinite(right) && isfinite(top) && isfinite(bottom) &&
                   right>left && bottom>top && right>candidate && left<candidate+panel_width &&
                   top<panel_bottom && bottom>y){blocked=1;break;}
                uint32_t parent=WORD_AT(owner+0x2cu);
                if(!parent)break;
                if(!guest_writable(parent,0x23c) || WORD_AT(parent+0x170u)!=owner)break;
                owner=parent;
                if(depth==15)blocked=1;
            }
            if(!blocked){x=candidate;placed=1;}
        }
        if(!placed){restore_registers(&saved);g_esp=frame+4u;return;}
    }
    uint32_t title=mapmaker_panel_storage+16u+4u*512u;
    uint32_t mouse=title+256u,keyboard=mouse+3u*256u;
    strcpy((char *)(g_xbox_mem_offset+(uintptr_t)title),mouse_count?"MOUSE CONTROLS":"KEYBOARD");
    strcpy((char *)(g_xbox_mem_offset+(uintptr_t)keyboard),"KEYBOARD");
    int mouse_keys[3];uint32_t mouse_colours[3]={0x7f7f7f7fu,0x7f7f7f7fu,0x7f7f7f7fu};unsigned row=0;
    if(mouse_count) {
        if(primary[0]) {
            strcpy((char *)(g_xbox_mem_offset+(uintptr_t)(mouse+row*256u)),primary);
            mouse_colours[row]=primary_colour;mouse_keys[row++]=1;
        }
        strcpy((char *)(g_xbox_mem_offset+(uintptr_t)(mouse+row*256u)),root?"Right drag: Pan map":"Right click: Back");
        mouse_keys[row++]=2;
        if(root) {
            strcpy((char *)(g_xbox_mem_offset+(uintptr_t)(mouse+row*256u)),"Wheel: Zoom");
            mouse_keys[row++]=0x86; /* supplied wheel icon, not a rebound gameplay action */
        }
    }
    uint32_t font=guest_call(sub_0003FA10,1,18u),align=WORD_AT(0x007E7260u);
    WORD_AT(0x007E7260u)=0;
    guest_call(sub_00022FF0,0);
    guest_call(sub_0001A2E0,5,bits(x),bits(y),bits(x+panel_width),bits(panel_bottom),0x14142170u);
    mapmaker_panel_text(title,x+10.f,y+4.f,panel_width-20.f,14.f,0x7f7f7f7fu);
    float key_y=y+22.f;
    for(unsigned i=0;i<mouse_count;i++)mapmaker_panel_mouse(mouse+i*256u,mouse_keys[i],x+10.f,key_y+i*20.f,panel_width-20.f,mouse_colours[i]);
    if(mouse_count) {
        key_y+=20.f*mouse_count+2.f;
        guest_call(sub_0001A2E0,5,bits(x+10.f),bits(key_y),bits(x+panel_width-10.f),bits(key_y+1.f),0x746b957fu);
        mapmaker_panel_text(keyboard,x+10.f,key_y+5.f,panel_width-20.f,12.f,0x6262777fu);
        key_y+=24.f;
    }
    for(unsigned i=0;i<count;i++)mapmaker_panel_text(mapmaker_panel_storage+16u+i*512u,
        x+10.f,key_y+i*20.f,panel_width-20.f,14.f,colours[i]);
    WORD_AT(0x007E7260u)=align;guest_call(sub_0003FA10,1,font);
    restore_registers(&saved);g_esp=frame+4u;
}

void pc_display_mapmaker_prompt(void (*original)(void))
{
    uint32_t frame=g_esp;
    if(!guest_writable(frame,20) || WORD_AT(frame)!=0x0030AF8Bu ||
       WORD_AT(0x0079094Cu)!=102u || WORD_AT(frame+12)>3u) {original();return;}
    if(!pc_prompts_keyboard_active()) {
#if TSFP_INPUT_ICONS && defined(TSFP_CONTROLLER_ICONS)
        int icon=input_controller_lookup['1'+WORD_AT(frame+12)];
        if(icon>=0) {
            /* 81980's native24x22 cell and enabled/disabled tint. Use the
             * same supplied artwork/sizing path as the rest of the game. */
            int32_t x=(int32_t)WORD_AT(frame+4),y=(int32_t)WORD_AT(frame+8);
            if(x>=-8192 && x<=8192 && y>=-8192 && y<=8192) {
                PcKeycapCap cap;memset(&cap,0,sizeof cap);
                cap.x=x;cap.y=y;cap.r=x+24;cap.b=y+22;
                cap.colour=WORD_AT(frame+16)?0x7f7f7f7fu:0x5f5f5f3fu;
                cap.styled=cap.controller=1;cap.icon=icon;
                GuestRegisters saved;save_registers(&saved);
                guest_call(sub_00022FF0,0);input_icon_paint(&cap);
                guest_call(sub_00022FF0,0);restore_registers(&saved);
                g_esp=frame+4u;return;
            }
        }
#endif
        original();return;
    }
    /* The controller renderer shows all four buttons, dimming unused ones.
     * Keyboard hints show only the actions available in this editor state. */
    if(!WORD_AT(frame+16)) {g_esp+=4;return;}
    char token[3]={'\v',(char)('1'+WORD_AT(frame+12)),0},label[192];
    if(!pc_prompts_rewrite(token,label,sizeof label)) {original();return;}
    if(!mapmaker_prompt_storage)mapmaker_prompt_storage=xbox_HeapAlloc(200,4);
    if(!guest_writable(mapmaker_prompt_storage,200)) {original();return;}
    GuestRegisters saved;save_registers(&saved);
    uint32_t text=mapmaker_prompt_storage+8u;
    memcpy((void *)(g_xbox_mem_offset+(uintptr_t)text),label,strlen(label)+1);
    extern void sub_0003FA10(void),sub_0003F8D0(void),sub_0003FCF0(void),sub_00041DC0(void);
    uint32_t font=guest_call(sub_0003FA10,1,18u);
    uint32_t align=WORD_AT(0x007E7260u),sx=WORD_AT(0x007E7270u),sy=WORD_AT(0x007E7280u);
    WORD_AT(0x007E7260u)=0;
    guest_call(sub_0003FCF0,4,mapmaker_prompt_storage,mapmaker_prompt_storage+4u,text,0u);
    float w=FLOAT_AT(mapmaker_prompt_storage),h=FLOAT_AT(mapmaker_prompt_storage+4u);
    float fit=pc_ui_caption_fit(24.f,20.f,w,h);
    guest_call(sub_00022FF0,0);
    FLOAT_AT(0x007E7270u)*=fit;FLOAT_AT(0x007E7280u)*=fit;
    guest_call(sub_0003F8D0,0);
    float x=(float)(int32_t)WORD_AT(frame+4)+(24.f-w*fit)*.5f;
    float y=pc_ui_caption_y((float)(int32_t)WORD_AT(frame+8),22.f,h*fit,settings_row_text_top(text));
    guest_call(sub_00041DC0,4,bits(x),bits(y),text,0x7f7f7f7fu);
    guest_call(sub_00022FF0,0);
    WORD_AT(0x007E7270u)=sx;WORD_AT(0x007E7280u)=sy;
    guest_call(sub_0003F8D0,0);WORD_AT(0x007E7260u)=align;
    guest_call(sub_0003FA10,1,font);
    restore_registers(&saved);g_esp=frame+4u;
}
