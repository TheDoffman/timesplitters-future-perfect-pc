/* Story cameras use peer-local assets and callbacks. Share authored camera tags,
   numeric fades and the primary hero's pose; never send camera/model pointers. */
#ifdef _WIN32
extern void sub_000C6100(void),sub_000D4B00(void),sub_000D4BE0(void);
extern void sub_000CC170(void),sub_000C9C90(void),sub_000D2DE0(void);
typedef struct StoryCinematic {
    uint32_t magic,match,serial,active,pose_present,opening,view_visible;
    uint32_t cue_serial,cue_active,cue_tag,cue_flags,cue_mode;
    uint32_t fade_present,fade[7];
    uint32_t feed_serial,feed_active,feed_tag,feed_target;
    float feed_remaining;
    uint32_t rally_serial,rally_mask,control_lock;
    float rally[3][4]; /* guest feet and heading, never peer pointers */
    PcCharacterPose pose;
} StoryCinematic;
#define STORY_CINE_MAGIC 0x37594353u
#define STORY_CINE_POSE_MAGIC 0x37505953u
#define STORY_CINE_BASE_BYTES offsetof(StoryCinematic,pose)
typedef struct StoryCinematicBase {uint8_t state[STORY_CINE_BASE_BYTES];uint32_t checksum;} StoryCinematicBase;
typedef struct StoryCinematicPose {uint32_t magic,match,serial,checksum;PcCharacterPose pose;} StoryCinematicPose;
_Static_assert(sizeof(StoryCinematicBase)+4u<=256u,"Cinematic state sender limit");
_Static_assert(sizeof(StoryCinematicPose)+4u<=256u,"Cinematic pose sender limit");
static StoryCinematic story_cine_state,story_cine_pending;
static uint32_t story_cine_serial,story_cine_seen,story_cine_checksum_pending,story_cine_tick;
static uint32_t story_cine_cue_serial,story_cine_cue_active,story_cine_cue_tag,story_cine_cue_flags,story_cine_cue_mode;
static uint32_t story_cine_cue_applied,story_cine_anchor,story_cine_owner;
static uint32_t story_cine_feed_applied,story_cine_control_held;
static unsigned story_cine_parts;
static uint32_t story_cine_rally_applied[4];
static int story_cine_published,story_cine_replay,story_cine_was_active,story_cine_guard_saw_scene,story_cine_sniper_complete;
static uint32_t story_cine_inventory_context,story_cine_inventory_actor,story_cine_inventory_weapon;
static int story_cine_session(void)
{ return story_npc_session() && story_campaign_gameplay(); }
static void story_cine_reset(void)
{
    memset(&story_cine_state,0,sizeof story_cine_state);memset(&story_cine_pending,0,sizeof story_cine_pending);
    story_cine_serial=story_cine_seen=story_cine_parts=0;
    story_cine_cue_serial=story_cine_cue_active=story_cine_cue_tag=story_cine_cue_flags=story_cine_cue_mode=0;
    story_cine_cue_applied=story_cine_anchor=story_cine_owner=0;story_cine_published=story_cine_replay=story_cine_was_active=0;
    story_cine_feed_applied=story_cine_control_held=0;story_cine_guard_saw_scene=story_cine_sniper_complete=0;story_rejoin_view_pending=0;
    memset(story_cine_rally_applied,0,sizeof story_cine_rally_applied);
    story_cine_inventory_context=story_cine_inventory_actor=story_cine_inventory_weapon=0;
}
static void story_cine_inventory(uint32_t context,int begin)
{
    if(!story_lobby_mission || WORD_AT(0x76b140u)!=2u || !guest_writable(context,0x1584u) || WORD_AT(context+4u)!=0u) return;
    const uint32_t body=WORD_AT(context+0x14u);
    if(!guest_writable(body,0x154u) || WORD_AT(body+0x150u)!=context) return;
    const uint32_t actor=WORD_AT(body+0x7cu);
    if(!guest_writable(actor,0xea0u) || WORD_AT(actor)!=body) return;
    if(begin) {
        const uint32_t weapon=WORD_AT(actor+0x94u);
        if(weapon<70u && *(const uint8_t *)((uintptr_t)(actor+0x54cu+weapon)+g_xbox_mem_offset)) {
            story_cine_inventory_context=context;story_cine_inventory_actor=actor;story_cine_inventory_weapon=weapon;
        }
    } else if(story_cine_inventory_context==context && WORD_AT(context+0x114u)==2u) {
        if(story_cine_inventory_actor==actor &&
           *(const uint8_t *)((uintptr_t)(actor+0x54cu+story_cine_inventory_weapon)+g_xbox_mem_offset)) {
            GuestRegisters saved;save_registers(&saved);
            guest_call(sub_001BA130,2,actor,story_cine_inventory_weapon);
            restore_registers(&saved);
        }
        story_cine_inventory_context=0;
    }
}
static uint32_t story_cine_checksum(const StoryCinematic *s)
{
    const uint8_t *bytes=(const uint8_t *)s;uint32_t hash=2166136261u;
    for(unsigned i=0;i<sizeof *s;i++) hash=(hash^bytes[i])*16777619u;
    return hash;
}
static int story_cine_valid(const StoryCinematic *s,int complete)
{
    if(s->magic!=STORY_CINE_MAGIC || !s->serial || s->active>1u || s->pose_present>1u || s->opening>1u ||
       s->view_visible>1u || s->cue_active>1u || s->cue_flags>65535u || s->cue_mode>64u || s->fade_present>1u ||
       (s->cue_active && (!s->cue_serial || !s->cue_tag))) return 0;
    if(s->control_lock>1u || s->rally_mask&~14u || (s->rally_mask && !s->rally_serial)) return 0;
    for(unsigned slot=0;slot<3u;slot++) for(unsigned axis=0;axis<4u;axis++)
        if(!isfinite(s->rally[slot][axis]) || fabsf(s->rally[slot][axis])>1000000.f) return 0;
    if(complete && s->pose_present && !pc_character_pose_valid(&s->pose)) return 0;
    if(s->feed_active>1u || (s->feed_active && (!s->feed_serial || !s->feed_tag)) ||
       !isfinite(s->feed_remaining) || s->feed_remaining<0.f || s->feed_remaining>3600.f) return 0;
    if(s->fade_present) {
        for(unsigned i=0;i<=4u;i+=2u) {
            float value;memcpy(&value,s->fade+i,4u);
            if(!isfinite(value) || fabsf(value)>1000000.f) return 0;
        }
        if(s->fade[6]>1u) return 0;
    }
    return 1;
}
static uint32_t story_cine_local_context(void)
{
    const uint32_t contexts=WORD_AT(0x007b0c48u);const unsigned count=story_npc_humans();
    if(!contexts || !guest_writable(contexts,count*0x1584u)) return 0;
    for(unsigned slot=0;slot<count;slot++) {
        const uint32_t context=contexts+slot*0x1584u,camera=WORD_AT(context+8u);
        if(WORD_AT(context)==slot && WORD_AT(context+4u)==0u && camera && guest_writable(camera,0x350u)) return context;
    }
    return 0;
}
static uint32_t story_cine_camera_tag(uint32_t descriptor)
{
    const uint32_t pool=WORD_AT(0x00733100u),count=WORD_AT(0x00733104u);
    if(!pool || !count || count>4096u || descriptor<pool ||
       (descriptor-pool)%0xc0u || (descriptor-pool)/0xc0u>=count || !guest_writable(descriptor,0xc0u)) return 0;
    return WORD_AT(descriptor+0xbcu);
}
static int story_cine_script(void (*original)(void),uint32_t address)
{
    if((address!=0x000d4b00u && address!=0x000d4be0u) || story_cine_replay ||
       !story_cine_session() || !story_cine_local_context()) return 0;
    if(WORD_AT(0x0076b140u)==2u) {g_esp+=4u;return 1;}
    if(WORD_AT(0x0076b140u)!=1u || !guest_writable(g_esp,address==0x000d4b00u?28u:8u)) return 0;
    const uint32_t context=WORD_AT(g_esp+4u),pool=WORD_AT(0x007b0c48u);
    if(context<pool || !pool || (context-pool)%0x1584u ||
       (context-pool)/0x1584u>=story_npc_humans() || !guest_writable(context,0x1584u)) return 0;
    uint32_t tag=0,flags=0,mode=0;
    if(address==0x000d4b00u) {
        tag=story_cine_camera_tag(WORD_AT(g_esp+8u));flags=WORD_AT(g_esp+16u);mode=WORD_AT(g_esp+20u);
        if(!tag || flags>65535u || mode>64u) return 0;
    } else if(!story_cine_cue_active) return 0;
    const int duplicate=address==0x000d4b00u && story_cine_cue_active &&
        story_cine_cue_tag==tag && story_cine_cue_flags==flags && story_cine_cue_mode==mode;
    const int sniper_end=address==0x000d4be0u && story_cine_cue_tag==0x5343414du;
    const uint32_t frame=g_esp;
    uint32_t owner=context;
    if(address==0x000d4b00u && !guest_writable(WORD_AT(context+8u),0x350u))
        owner=story_cine_local_context();
    else if(address==0x000d4be0u && context==story_cine_anchor && story_cine_owner)
        owner=story_cine_owner;
    /* A remote human has no host view. Native Local Story hides the other
       role's view when that human starts a camera; with no camera to tick,
       its end callback never runs. Let the host's real view own playback,
       while retaining the triggering role as the scene's rally anchor. */
    WORD_AT(frame+4u)=owner;
    original();
    WORD_AT(frame+4u)=context;
    if(address==0x000d4b00u && owner!=context) {
        GuestRegisters saved;save_registers(&saved);
        if(WORD_AT(context+0x114u)!=16u && WORD_AT(context+0x114u)!=256u)
            guest_call(sub_000D2CE0,2,context,256u);
        /* The camera owner alone executes the native script callbacks. */
        WORD_AT(context+0x157cu)=WORD_AT(context+0x1580u)=0u;
        restore_registers(&saved);
    }
    if(sniper_end) story_cine_sniper_complete=1;
    /* Local co-op may start the same scene for both authored roles. Capture
       the first triggering human, without restarting the peer camera twice. */
    if(duplicate) return 1;
    if(address==0x000d4b00u) {story_cine_anchor=context;story_cine_owner=owner;}
    else story_cine_owner=0;
    if(!++story_cine_cue_serial) ++story_cine_cue_serial;
    story_cine_cue_active=address==0x000d4b00u;story_cine_cue_tag=tag;
    story_cine_cue_flags=flags;story_cine_cue_mode=mode;
    if(getenv("TSFP_STORY_TRACE")) fprintf(stderr,"[PC-STORY-CINE] host cue=%u active=%u tag=%08X\n",
        story_cine_cue_serial,story_cine_cue_active,tag);
    return 1;
}
static int story_cine_receive(uint32_t peer,uint32_t payload,uint32_t type,uint32_t length)
{
    if(type!=0x1eu || !guest_writable(payload,4u)) return 0;
    const uint32_t magic=WORD_AT(payload);
    if(magic!=STORY_CINE_MAGIC && magic!=STORY_CINE_POSE_MAGIC) return 0;
    if(WORD_AT(0x0076b140u)!=2u || !guest_writable(peer,4u) || WORD_AT(peer)!=WORD_AT(0x00774040u)) return 1;
    StoryCinematic base;memset(&base,0,sizeof base);
    StoryCinematicPose pose;memset(&pose,0,sizeof pose);
    uint32_t match,serial,checksum,part;
    if(magic==STORY_CINE_MAGIC && length>=sizeof(StoryCinematicBase) && length<=sizeof(StoryCinematicBase)+4u &&
       guest_writable(payload,sizeof(StoryCinematicBase))) {
        StoryCinematicBase packet;memcpy(&packet,(const void *)((uintptr_t)payload+g_xbox_mem_offset),sizeof packet);
        memcpy(&base,packet.state,STORY_CINE_BASE_BYTES);
        if(!story_cine_valid(&base,0)) return 1;
        match=base.match;serial=base.serial;checksum=packet.checksum;part=1u;
    } else if(magic==STORY_CINE_POSE_MAGIC && length>=sizeof pose && length<=sizeof pose+4u && guest_writable(payload,sizeof pose)) {
        memcpy(&pose,(const void *)((uintptr_t)payload+g_xbox_mem_offset),sizeof pose);
        if(!pose.serial || !pc_character_pose_valid(&pose.pose)) return 1;
        match=pose.match;serial=pose.serial;checksum=pose.checksum;part=2u;
    } else return 1;
    if(match!=story_npc_match() || (int32_t)(serial-story_cine_seen)<=0 ||
       (story_cine_parts && (int32_t)(serial-story_cine_pending.serial)<0)) return 1;
    if(!story_cine_parts || story_cine_pending.serial!=serial || story_cine_pending.match!=match || story_cine_checksum_pending!=checksum) {
        memset(&story_cine_pending,0,sizeof story_cine_pending);story_cine_parts=0;
        story_cine_pending.serial=serial;story_cine_pending.match=match;story_cine_checksum_pending=checksum;
    }
    if(part==1u) memcpy(&story_cine_pending,&base,STORY_CINE_BASE_BYTES);
    else story_cine_pending.pose=pose.pose;
    story_cine_parts|=part;
    if((story_cine_parts&1u) && (!story_cine_pending.pose_present || (story_cine_parts&2u)) &&
       story_cine_checksum(&story_cine_pending)==checksum && story_cine_valid(&story_cine_pending,1)) {
        story_cine_state=story_cine_pending;story_cine_seen=serial;story_cine_parts=0;
        if(getenv("TSFP_STORY_TRACE")) {
            static unsigned observations;
            if(observations++<8u) fprintf(stderr,"[PC-STORY-CINE] guest snapshot serial=%u active=%u pose=%u opening=%u\n",serial,story_cine_state.active,story_cine_state.pose_present,story_cine_state.opening);
        }
    }
    return 1;
}
static int story_cine_camera(uint32_t context,int begin,uint32_t tag,uint32_t flags,uint32_t mode)
{
    GuestRegisters saved;save_registers(&saved);
    uint32_t descriptor=0;
    if(begin) {
        descriptor=guest_call(sub_000C6100,1,tag);
        if(!descriptor || story_cine_camera_tag(descriptor)!=tag) {restore_registers(&saved);return 0;}
    }
    const uint32_t contexts=WORD_AT(0x007b0c48u),count=WORD_AT(0x00790950u),current=WORD_AT(0x007b0c7cu);
    /* Original Local Story has a camera for every context. Online has only
       one local view, so scope the original begin/end loops to that view. */
    WORD_AT(0x007b0c48u)=context;WORD_AT(0x00790950u)=1u;WORD_AT(0x007b0c7cu)=context;
    story_cine_replay=1;
    if(begin) {
        const int host=WORD_AT(0x0076b140u)==1u;
        guest_call(sub_000D4B00,6,context,descriptor,host?WORD_AT(context+0x157cu):0u,
            flags,mode,host?WORD_AT(context+0x1580u):0u);
    }
    else {
        WORD_AT(context+0x1580u)=0u; /* guest does not run the host's Story end callback */
        guest_call(sub_000D4BE0,1,context);
    }
    story_cine_replay=0;
    WORD_AT(0x007b0c48u)=contexts;WORD_AT(0x00790950u)=count;WORD_AT(0x007b0c7cu)=current;
    restore_registers(&saved);return 1;
}
static void story_cine_host_camera_recover(void)
{
    if(!story_cine_cue_active || !story_cine_owner || story_cine_owner!=story_cine_local_context()) return;
    const uint32_t camera=WORD_AT(story_cine_owner+8u);
    /* Authored co-op warps can return the new owner to first person too.
       Restore playback, retaining host callbacks and the original cue/anchor. */
    if(guest_writable(camera,0x270u) && WORD_AT(camera+0x218u)==0u &&
       story_cine_camera_tag(WORD_AT(camera+0x26cu))!=story_cine_cue_tag)
        story_cine_camera(story_cine_owner,1,story_cine_cue_tag,story_cine_cue_flags,story_cine_cue_mode);
}
/* Stage every guest at the host's scene boundary, including the second
   original Local Story role. Its local script timing is not network authority. */
static void story_cine_rally_prepare(StoryCinematic *s)
{
    s->rally_serial=story_cine_state.rally_serial;s->rally_mask=story_cine_state.rally_mask;
    memcpy(s->rally,story_cine_state.rally,sizeof s->rally);
    const unsigned count=story_npc_humans();
    if(count<2u || count>4u || s->opening || !s->active) return;
    const uint32_t pool=WORD_AT(0x007b0c48u);
    if(!guest_writable(pool,count*0x1584u)) return;
    const uint32_t anchor=story_cine_anchor>=pool && (story_cine_anchor-pool)%0x1584u==0u &&
        (story_cine_anchor-pool)/0x1584u<count ? story_cine_anchor : pool;
    float feet[3],heading;
    memcpy(feet,(const void *)((uintptr_t)(anchor+0xa8u)+g_xbox_mem_offset),12u);
    memcpy(&heading,(const void *)((uintptr_t)(anchor+0x100u)+g_xbox_mem_offset),4u);
    for(unsigned axis=0;axis<3u;axis++) if(!isfinite(feet[axis]) || fabsf(feet[axis])>999990.f) return;
    if(!isfinite(heading) || fabsf(heading)>1000000.f) return;
    s->rally_mask=0;
    for(unsigned slot=1;slot<count;slot++) {
        const uint32_t context=pool+slot*0x1584u,body=WORD_AT(context+0x14u);
        if(WORD_AT(context)!=slot || WORD_AT(context+0x114u)==16u ||
           !guest_writable(body,0x2e8u) || WORD_AT(body+0x150u)!=context) continue;
        memcpy(s->rally[slot-1u],feet,12u);
        /* A guest can be the anchor. Offsetting that same owned human feeds
           its new position back into the next host snapshot every frame. */
        if(context!=anchor) {
            s->rally[slot-1u][0]+=slot==1u?0.f:slot==2u?-1.25f:1.25f;
            s->rally[slot-1u][2]+=1.25f;
        }
        s->rally[slot-1u][3]=heading;
        s->rally_mask|=1u<<slot;
    }
    /* Script camera begin precedes the authored human warp in the same game
       update. Refresh the anchor during the scene instead of retaining the
       pre-warp checkpoint position until its end. Stable samples keep serial. */
    if(s->active!=story_cine_state.active || s->rally_mask!=story_cine_state.rally_mask ||
       memcmp(s->rally,story_cine_state.rally,sizeof s->rally))
        if(!++s->rally_serial) ++s->rally_serial;
}
static void story_cine_rally_apply(const StoryCinematic *s)
{
    const unsigned count=story_npc_humans(),role=WORD_AT(0x0076b140u);
    const uint32_t pool=WORD_AT(0x007b0c48u);
    /* Inactive snapshots may retain a rally that this peer never applied.
       Camera end grants control; it must never trigger a delayed placement. */
    if(!s->active || !s->rally_serial || count<2u || count>4u || !guest_writable(pool,count*0x1584u)) return;
    GuestRegisters saved;save_registers(&saved);
    for(unsigned slot=1;slot<count;slot++) {
        const uint32_t context=pool+slot*0x1584u,body=WORD_AT(context+0x14u);
        if(!(s->rally_mask&(1u<<slot)) ||
           ((int32_t)(s->rally_serial-story_cine_rally_applied[slot])<=0 && !(role==2u && s->active)) ||
           (role==1u && slot==1u) ||
           WORD_AT(context)!=slot || (role==2u && WORD_AT(context+4u)!=0u) ||
           !guest_writable(body,0x2e8u) || WORD_AT(body+0x150u)!=context ||
           !guest_writable(WORD_AT(body+0x7cu),0xea0u) || WORD_AT(context+0x114u)==16u) continue;
        if(role!=2u || !story_rejoin_view_pending) {
            memcpy((void *)((uintptr_t)(context+0xa8u)+g_xbox_mem_offset),s->rally[slot-1u],12u);
            memcpy((void *)((uintptr_t)(context+0x100u)+g_xbox_mem_offset),s->rally[slot-1u]+3,4u);
            guest_call(sub_000D2DE0,1,context); /* body, movement history, room and velocity */
            pc_network_bots_entity_refresh(body);
            /* State-only script scenes need the same input lock as camera
               cues. Keep native guest root motion from moving the staged view. */
            if(role==2u) {
                WORD_AT(WORD_AT(body+0x7cu)+0xc04u)=0u;
                if(s->active && WORD_AT(context+0x114u)!=256u) guest_call(sub_000D2CE0,2,context,256u);
            }
        }
        story_cine_rally_applied[slot]=s->rally_serial;
    }
    restore_registers(&saved);
}
static void story_cine_control_prepare(StoryCinematic *s,uint32_t context)
{
    if(story_lobby_mission!=0u) {
        /* Later missions use their authored camera lifetime. The hanging
           opening and sniper preparation guard belong only to mission one. */
        s->control_lock=s->active;
        return;
    }
    const int guard=!!(WORD_AT(context+0xcu)&0x8000u);
    if(!guard) story_cine_guard_saw_scene=0;
    else if(s->active) story_cine_guard_saw_scene=1;
    /* The authored guard outlives camera end briefly. Do not introduce a
       second input freeze during that tail after the player regains the view. */
    s->control_lock=!s->opening && guard &&
        (s->active || (!story_cine_guard_saw_scene && !story_cine_sniper_complete));
}
static int story_cine_host_active(int opening,uint32_t context)
{
    /* Once a camera cue has an explicit end, residual human/global script
       state cannot reopen it. Only a new authored begin can start another. */
    return opening || (story_cine_cue_serial ? story_cine_cue_active :
        (WORD_AT(context+0x114u)==256u || !!(WORD_AT(0x007de45cu)&0x02000000u)));
}
static void story_cine_frame(void)
{
    if(!story_cine_session() || WORD_AT(0x007de30cu)!=7u) return;
    const uint32_t role=WORD_AT(0x0076b140u);
    if(role==1u) {
        const uint32_t context=WORD_AT(0x007b0c48u),tick=WORD_AT(0x007de318u),frame=g_esp,node=WORD_AT(0x00774028u);
        if(story_cine_published && story_cine_tick==tick) return;
        if(getenv("TSFP_STORY_TRACE")) {
            static unsigned guard_observations;
            if(guard_observations++<4u) fprintf(stderr,"[PC-STORY-CINE] host guard context=%08X port=%u frame=%08X node=%08X writable=%d/%d/%d\n",
                context,context && guest_writable(context,8u)?WORD_AT(context+4u):99u,frame,node,
                guest_writable(context,0x1584u),frame>=2048u && guest_writable(frame-2048u,2048u),guest_writable(node,0x35u));
        }
        if(!context || !guest_writable(context,0x1584u) || WORD_AT(context+4u)!=0u || frame<2048u ||
           !guest_writable(frame-2048u,2048u) || !guest_writable(node,0x35u)) return;
        story_cine_host_camera_recover();
        const uint32_t entity=WORD_AT(context+0x14u),bookmarks=WORD_AT(0x0075f5d0u);
        if(!entity || !guest_writable(entity,0x154u)) return;
        StoryCinematic s;memset(&s,0,sizeof s);
        s.magic=STORY_CINE_MAGIC;s.match=story_npc_match();
        if(!++story_cine_serial) ++story_cine_serial;
        s.serial=story_cine_serial;
        /* Mode3 remains selected during ordinary gameplay until another cue.
           It cannot own the lifetime of the opening's frozen pose replay. */
        s.opening=story_lobby_mission==0u && !story_loadout_host[0].equipped &&
            !(bookmarks && guest_writable(bookmarks,8u) && story_checkpoint_available(WORD_AT(bookmarks+4u)));
        s.active=(uint32_t)story_cine_host_active((int)s.opening,context);
        /* The first mission's script preparation guard begins before SCAM.
           It is a phase marker, not a replicated set of arbitrary context bits.
           Hold peer input during its lead-in, then release at camera end. */
        story_cine_control_prepare(&s,context);
        const uint32_t camera=WORD_AT(context+8u);
        if(!camera || !guest_writable(camera,0x220u)) return;
        s.view_visible=WORD_AT(camera+0x21cu)&1u;
        s.cue_serial=story_cine_cue_serial;s.cue_active=story_cine_cue_active;
        s.cue_tag=story_cine_cue_tag;s.cue_flags=story_cine_cue_flags;s.cue_mode=story_cine_cue_mode;
        const uint32_t fade=WORD_AT(0x0070e164u),model=WORD_AT(entity+4u);
        if(fade && guest_writable(fade,0x24u)) {
            s.fade_present=1;memcpy(s.fade,(const void *)((uintptr_t)(fade+8u)+g_xbox_mem_offset),sizeof s.fade);
        }
        if(s.active && model && guest_writable(model,0x200u)) {
            pc_character_pose_read(&s.pose,(const void *)((uintptr_t)model+g_xbox_mem_offset),(const void *)((uintptr_t)WORD_AT(entity+0x7cu)+g_xbox_mem_offset));
            s.pose_present=(uint32_t)pc_character_pose_valid(&s.pose);
        }
        if(!s.pose_present) memset(&s.pose,0,sizeof s.pose);
        /* The inset uses its own camera733108, independently of the player's
           cinematic camera. Publish its authored descriptor and lifetime. */
        const uint32_t feed=WORD_AT(0x00733108u);
        if(feed && guest_writable(feed,0x2b0u)) {
            s.feed_tag=story_cine_camera_tag(WORD_AT(feed+0x26cu));
            s.feed_active=(WORD_AT(feed+0x21cu)&1u) && s.feed_tag;
            const uint32_t target=WORD_AT(feed+0x2a8u);
            if(guest_writable(target,0x64u)) s.feed_target=WORD_AT(target+0x60u);
            memcpy(&s.feed_remaining,(const void *)((uintptr_t)0x007330bcu+g_xbox_mem_offset),4u);
            if(!isfinite(s.feed_remaining) || s.feed_remaining<0.f || s.feed_remaining>3600.f) {
                s.feed_remaining=0.f;s.feed_active=0u;
            }
        }
        s.feed_serial=story_cine_state.feed_serial;
        if(s.feed_active!=story_cine_state.feed_active || s.feed_tag!=story_cine_state.feed_tag ||
           s.feed_target!=story_cine_state.feed_target || s.feed_remaining>story_cine_state.feed_remaining+.25f) {
            if(!++s.feed_serial) ++s.feed_serial;
        }
        if(getenv("TSFP_STORY_TRACE")) {
            static unsigned observations;
            if(observations++<16u) fprintf(stderr,"[PC-STORY-CINE] host snapshot tick=%u active=%u pose=%u opening=%u clip=%d/%d fade=%08X valid=%d\n",
                tick,s.active,s.pose_present,s.opening,s.pose.clip,s.pose.next_clip,fade,story_cine_valid(&s,1));
        }
        story_cine_rally_prepare(&s);
        if(!story_cine_valid(&s,1)) return;
        story_cine_rally_apply(&s);
        story_cine_state=s;story_cine_published=1;story_cine_tick=tick;
        const uint32_t checksum=story_cine_checksum(&s),buffer=frame-768u;
        StoryCinematicBase base;memcpy(base.state,&s,STORY_CINE_BASE_BYTES);base.checksum=checksum;
        WORD_AT(buffer)=0;memcpy((void *)((uintptr_t)(buffer+4u)+g_xbox_mem_offset),&base,sizeof base);
        GuestRegisters saved;save_registers(&saved);g_esp=frame-1280u;
        guest_call(sub_00353A90,5,node,0x1eu,buffer,(uint32_t)sizeof base+4u,1u);
        if(s.pose_present) {
            const StoryCinematicPose pose={STORY_CINE_POSE_MAGIC,s.match,s.serial,checksum,s.pose};
            WORD_AT(buffer)=0;memcpy((void *)((uintptr_t)(buffer+4u)+g_xbox_mem_offset),&pose,sizeof pose);
            guest_call(sub_00353A90,5,node,0x1eu,buffer,(uint32_t)sizeof pose+4u,1u);
        }
        restore_registers(&saved);return;
    }
    if(role!=2u || !story_cine_state.serial || story_cine_state.match!=story_npc_match()) return;
    const uint32_t context=story_cine_local_context();if(!context) return;
    const StoryCinematic *s=&story_cine_state;
    if(s->active && !story_cine_was_active) story_cine_inventory(context,1);
    story_cine_rally_apply(s);
    /* A late join has not observed the host's earlier camera-end transition.
       Rebind its locally created opening/shared Story camera to the owned body
       even when the first received snapshot is already ordinary gameplay. */
    if(story_rejoin_view_pending && !s->active) {
        const uint32_t camera=WORD_AT(context+8u),body=WORD_AT(context+0x14u);
        if(!guest_writable(body,0x154u) || WORD_AT(body+0x150u)!=context ||
           WORD_AT(context+0x114u)!=2u) return;
        const uint32_t target=guest_writable(camera,0x2b0u)?WORD_AT(camera+0x2a8u):0u;
        if(!story_cine_camera(context,0,0u,0u,0u)) return;
        story_rejoin_view_pending=0;story_cine_was_active=0;
        if(getenv("TSFP_STORY_TRACE")) fprintf(stderr,
            "[PC-STORY-REJOIN-VIEW] context=%08X old_target=%08X owned_body=%08X new_target=%08X\n",
            context,target,body,WORD_AT(camera+0x2a8u));
    }

    if(s->feed_serial && s->feed_serial!=story_cine_feed_applied &&
       guest_writable(WORD_AT(0x00733108u),0x1000u)) {
        GuestRegisters saved;save_registers(&saved);
        int applied=!s->feed_active;
        if(!s->feed_active) guest_call(sub_000C9C90,0);
        else {
            const uint32_t descriptor=guest_call(sub_000C6100,1,s->feed_tag);
            uint32_t target=WORD_AT(context+0x14u);
            if(s->feed_target) {
                target=0;const uint32_t pool=WORD_AT(0x0072f5e8u),count=WORD_AT(0x007b4facu);
                if(count<=16384u && guest_writable(pool,count*0x2e8u))
                    for(unsigned i=0;i<count;i++) {
                        const uint32_t candidate=pool+i*0x2e8u;
                        if(WORD_AT(candidate+0x60u)==s->feed_target && !(WORD_AT(candidate+0x28u)&0x80000000u)) {
                            target=candidate;break;
                        }
                    }
            }
            if(descriptor && story_cine_camera_tag(descriptor)==s->feed_tag && guest_writable(target,0x154u)) {
                uint32_t seconds;memcpy(&seconds,&s->feed_remaining,4u);
                guest_call(sub_000CC170,3,descriptor,seconds,target);applied=1;
            }
        }
        restore_registers(&saved);
        if(applied) story_cine_feed_applied=s->feed_serial;
    }
    const uint32_t owned_camera=WORD_AT(context+8u);
    /* Native25C525 returns Scotland's Local Story P2 to first person after
       the scripted warp: that player watches the shared P1 screen locally.
       Online guests own a full view. Recover a displaced camera while the
       host's cue is still active, without restarting an intact camera. */
    const int displaced=s->active && s->cue_active &&
        guest_writable(owned_camera,0x270u) && WORD_AT(owned_camera+0x218u)==0u &&
        story_cine_camera_tag(WORD_AT(owned_camera+0x26cu))!=s->cue_tag;
    if(s->cue_serial && ((int32_t)(s->cue_serial-story_cine_cue_applied)>0 || displaced)) {
        if(!story_cine_camera(context,(int)s->cue_active,s->cue_tag,s->cue_flags,s->cue_mode)) return;
        story_cine_cue_applied=s->cue_serial;
    } else if(story_cine_was_active && !s->active) {
        story_cine_camera(context,0,0u,0u,0u);
    }
    const uint32_t camera=WORD_AT(context+8u);
    /* CB110's original Local Story single-view camera policy disables slot1.
       Online owns a separate full view on that peer. Retain all local camera
       flags except the host-authored world-render enable bit. */
    if(camera && guest_writable(camera,0x220u)) {
        WORD_AT(camera+0x21cu)=(WORD_AT(camera+0x21cu)&~1u)|s->view_visible;
    }
    const uint32_t fade=WORD_AT(0x0070e164u);
    if(s->fade_present && fade && guest_writable(fade,0x24u)) {
        if(getenv("TSFP_STORY_TRACE") && WORD_AT(fade+0x20u)!=s->fade[6]) {
            static unsigned observations;
            if(observations++<16u) fprintf(stderr,"[PC-STORY-CINE] guest blackout %u -> host %u opening=%u\n",
                WORD_AT(fade+0x20u),s->fade[6],s->opening);
        }
        memcpy((void *)((uintptr_t)(fade+8u)+g_xbox_mem_offset),s->fade,sizeof s->fade);
    }
    const int camera_ended=s->cue_serial && !s->cue_active && !s->active;
    if(!story_rejoin_view_pending && (s->control_lock || story_cine_control_held || camera_ended)) {
        GuestRegisters saved;save_registers(&saved);
        const uint32_t state=WORD_AT(context+0x114u);
        if(s->control_lock && state==2u) {
            guest_call(sub_000D2CE0,2,context,256u);story_cine_control_held=context;
        } else if(!s->control_lock && !s->active && (story_cine_control_held==context || camera_ended) && state==256u) {
            guest_call(sub_000D2CE0,2,context,2u);
        }
        if(!s->control_lock) story_cine_control_held=0u;
        restore_registers(&saved);
    }
    if(!s->active) story_cine_inventory(context,0);
    story_cine_was_active=(int)s->active;
}
#endif

int pc_story_network_cinematic_pose(uint32_t entity)
{
#ifdef _WIN32
    if((WORD_AT(0x0076b140u)!=1u && WORD_AT(0x0076b140u)!=2u) ||
       !story_cine_session() || WORD_AT(0x007de30cu)!=7u || !story_cine_state.active ||
       !story_cine_state.pose_present || story_cine_state.match!=story_npc_match() ||
       !guest_writable(entity,0x154u)) return 0;
    const uint32_t context=WORD_AT(entity+0x150u),contexts=WORD_AT(0x007b0c48u);
    if(!context || !contexts || !guest_writable(context,0x1584u) || WORD_AT(context)>=story_npc_humans() ||
       context!=contexts+WORD_AT(context)*0x1584u || WORD_AT(context+0x14u)!=entity ||
       (WORD_AT(0x0076b140u)==1u && !WORD_AT(context))) return 0;
    pc_character_pose_present(entity,&story_cine_state.pose);return 1;
#else
    (void)entity;return 0;
#endif
}

void pc_story_network_world_visibility(void (*original)(void))
{
#ifdef _WIN32
    story_npc_visibility_prepare();
#endif
    original();
#ifdef _WIN32
    if(!story_cine_session() || story_pending_stage!=1u || story_checkpoint_serial || WORD_AT(0x007de30cu)!=7u) return;
    const unsigned role=WORD_AT(0x0076b140u);
    if(role!=1u && role!=2u) return;
    const StoryLoadout *pistol=role==1u?&story_loadout_host[0]:&story_loadout_pending[0];
    const uint32_t contexts=WORD_AT(0x007b0c48u);
    if(!contexts || !guest_writable(contexts,story_npc_humans()*0x1584u)) return;
    if(pistol->equipped && pistol->match==story_npc_match()) return;
    uint32_t hidden[12];unsigned hidden_count=0;
    for(unsigned slot=0;slot<story_npc_humans();slot++) {
        const uint32_t context=contexts+slot*0x1584u,entity=WORD_AT(context+0x14u);
        if(!guest_writable(entity,0x154u) || WORD_AT(entity+0x150u)!=context) continue;
        /* Original A0130 builds each world entity's per-view mask at+10 from
           the entity's culling mask. Hide the standing network body until the
           authored first-person handoff ends. Weapon/arm models stay local. */
        /* Both words are frame-local culling results, including high clip
           flags used by later passes. A hidden body has no visible clip region. */
        WORD_AT(entity+0x10u)=0;
        WORD_AT(entity+0x0cu)=0;
        hidden[hidden_count++]=entity;
        /* A0130 already copied the human mask into both attached world
           weapons. Clear those masks too; the view/arms model at entity+4
           remains local and must not be hidden. */
        const uint32_t actor=WORD_AT(entity+0x7cu);
        if(guest_writable(actor,0xea0u) && WORD_AT(actor)==entity) {
            for(unsigned hand=0;hand<2u;hand++) {
                const uint32_t attachment=WORD_AT(actor+0x18cu+hand*0x130u);
                /* 1BE870 stores the owning hand record at attachment+7c,
                   not the actor. The hand itself links back to the actor. */
                const uint32_t hand_record=actor+0xa4u+hand*0x130u;
                if(guest_writable(attachment,0x154u) && WORD_AT(attachment+0x7cu)==hand_record &&
                   WORD_AT(hand_record+0xecu)==actor) {
                    WORD_AT(attachment+0x10u)=0;
                    WORD_AT(attachment+0x0cu)=0;
                    hidden[hidden_count++]=attachment;
                }
            }
        }
    }
    /* A0130 has already queued visible bodies through9FBA0. Clearing their
       masks alone leaves that linked draw list intact. Remove only these
       world entries; the separate first-person draw still owns its models. */
    uint32_t cursor=WORD_AT(0x007b4cc0u);unsigned length=0;
    while(cursor && length<16384u) {
        if(!guest_writable(cursor,4u)) return;
        cursor=WORD_AT(cursor);++length;
    }
    if(cursor) return; /* Invalid/cyclic lists are never rewritten. */
    uint32_t link=0x007b4cc0u;
    for(unsigned i=0;i<length;i++) {
        const uint32_t entity=WORD_AT(link),next=WORD_AT(entity);
        int hide=0;for(unsigned j=0;j<hidden_count;j++) if(hidden[j]==entity) {hide=1;break;}
        if(hide) {
            WORD_AT(link)=next;
            if(WORD_AT(0x007b54d8u)) --WORD_AT(0x007b54d8u);
        } else link=entity;
    }
#endif
}
