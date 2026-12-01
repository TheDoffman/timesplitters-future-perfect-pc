/* Story D19F0 approaches actor+BC0 (cached muzzle world Y) by .01 per update.
   DA2A0 resets it to zero. Remote 25A7F0 uses that cache for its aim point;
   owned views use BB8 directly. Seed each new remote body from its native
   muzzle, then leave ordinary aiming and height smoothing to the engine. */
#ifdef _WIN32
typedef struct StoryHumanAimStart {
    uint32_t body,model,spawn,match,epoch,scene;
    float body_y;
} StoryHumanAimStart;
static StoryHumanAimStart story_human_aim_starts[4];
static void story_human_aim_frame(void)
{
    if(!story_campaign_gameplay() || story_cine_state.active || (WORD_AT(0x7de45cu)&0x02000000u)) {
        /* A guest can briefly become active before the first cinematic packet.
           Its body may still be at the constructor origin. The authored intro
           can warp it; acquire the final muzzle again when control returns. */
        memset(story_human_aim_starts,0,sizeof story_human_aim_starts);return;
    }
    if(WORD_AT(0x7de30cu)!=7u || (int32_t)WORD_AT(0x7497b4u)>0)return;
    const unsigned count=WORD_AT(0x790950u);
    const uint32_t contexts=WORD_AT(0x7b0c48u),actors=WORD_AT(0x7356d8u);
    if(count<2u || count>4u || count!=story_npc_humans() || !contexts || !actors ||
       !guest_writable(contexts,count*0x1584u))return;
    for(unsigned slot=0;slot<count;slot++) {
        const uint32_t context=contexts+slot*0x1584u,actor=actors+slot*0xea0u;
        const uint32_t body=WORD_AT(context+0x14u);
        StoryHumanAimStart *start=&story_human_aim_starts[slot];
        if(WORD_AT(context)!=slot || WORD_AT(context+0x114u)!=2u ||
           !guest_writable(actor,0xea0u) || WORD_AT(actor)!=body || WORD_AT(actor+8u)!=slot ||
           WORD_AT(actor+0x10u)!=2u || !guest_writable(body,0x25cu) || WORD_AT(body+0x20u)!=8u ||
           WORD_AT(body+0x7cu)!=actor || WORD_AT(body+0x150u)!=context) {
            memset(start,0,sizeof *start);continue;
        }
        if(WORD_AT(context+4u)!=UINT32_MAX || (WORD_AT(context+0xcu)&0x8000u) ||
           (WORD_AT(actor+0x2cu)&4u) || (WORD_AT(body+0x28u)&0x80000000u))continue;
        const uint32_t model=WORD_AT(body+4u);
        if(!model || !guest_writable(model,0x200u) || !WORD_AT(model+0x9cu) ||
           (WORD_AT(model+0xd0u)&1u))continue; /* Wait for the native arm layer. */
        float muzzle,cached,target,body_y;
        memcpy(&muzzle,(const void *)((uintptr_t)(actor+0xbb8u)+g_xbox_mem_offset),4);
        memcpy(&cached,(const void *)((uintptr_t)(actor+0xbc0u)+g_xbox_mem_offset),4);
        memcpy(&target,(const void *)((uintptr_t)(actor+0xb8cu)+g_xbox_mem_offset),4);
        memcpy(&body_y,(const void *)((uintptr_t)(body+0x68u)+g_xbox_mem_offset),4);
        if(!isfinite(muzzle) || !isfinite(cached) || !isfinite(target) || !isfinite(body_y))continue;
        const StoryHumanAimStart current={body,model,WORD_AT(body+0x258u),story_npc_match(),
            story_reload_epoch,WORD_AT(0x79094cu),body_y};
        const int same=!memcmp(start,&current,offsetof(StoryHumanAimStart,body_y));
        /* The first owner movement packet can place an already active replica
           after an intro was skipped. A >4-unit vertical discontinuity in one
           observation is a warp, not the normal muzzle/step easing. */
        if(same && fabsf(body_y-start->body_y)<=4.f) {start->body_y=body_y;continue;}
        const float corrected=target+(muzzle-cached);
        if(!isfinite(corrected))continue;
        WORD_AT(actor+0xbc0u)=WORD_AT(actor+0xbb8u);
        memcpy((void *)((uintptr_t)(actor+0xb8cu)+g_xbox_mem_offset),&corrected,4);
        /* Original57880 and57550 recognize -999 as an uninitialized filter.
           Let them establish the current target instead of easing from spawn. */
        const float unset=-999.f;
        memcpy((void *)((uintptr_t)(actor+0xb94u)+g_xbox_mem_offset),&unset,4);
        memcpy((void *)((uintptr_t)(model+0xc0u)+g_xbox_mem_offset),&unset,4);
        *start=current;
        if(getenv("TSFP_STORY_TRACE")) {
            static unsigned observations[4];
            if(observations[slot]++<4u)fprintf(stderr,"[PC-STORY-AIM] slot=%u epoch=%u tick=%u muzzle=%.6f cached=%.6f body_y=%.6f\n",
                slot,story_reload_epoch,WORD_AT(0x7de318u),muzzle,cached,body_y);
        }
    }
}
#endif
