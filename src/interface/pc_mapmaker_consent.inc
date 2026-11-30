/* 123CD..123CF are verified unused INT3 padding in US 45410066, following
 * Story's 123C9..123CC callbacks. Use the native modal/menu input path. */
#define MAP_CONSENT_BUILD 0x123cdu
#define MAP_CONSENT_SELECT 0x123ceu
#define MAP_CONSENT_BACK 0x123cfu
static struct {
    uint32_t storage,parent,previous;unsigned active;
    PcNetworkMapOffer offer;
} mapmaker_consent;
static uint32_t mapmaker_consent_text(unsigned slot,const char *value)
{
    uint32_t p=mapmaker_consent.storage+16u+slot*128u;
    snprintf((char *)((uintptr_t)p+g_xbox_mem_offset),128,"%s",value);return p;
}
static void mapmaker_consent_close(void)
{
    if(!mapmaker_consent.active)return;
    mapmaker_consent.active=0;
    const uint32_t leaf=mp_leaf();
    if(leaf && WORD_AT(leaf+4u)==mapmaker_consent.storage &&
       WORD_AT(leaf+0x2cu)==mapmaker_consent.parent)
        guest_call(sub_00079B70,2,mapmaker_consent.parent,mapmaker_consent.previous);
}
static void mapmaker_consent_answer(int accept)
{
    if(!mapmaker_consent.active)return;
    const int current=pc_network_map_decide(&mapmaker_consent.offer,accept);
    mapmaker_consent_close();
    if(current && !accept) {
        /* Declining leaves the native session so the host can stop waiting.
         * Use the same teardown/startup contract as existing menu exits. */
        pc_network_map_tick();
        if(mp_ui.source!=2u && pc_online_menu_active())
            mp_connection_ended("Custom map declined. You have left the match.");
        else {
            mp_retire_native_session(WORD_AT(0x7613e4u));
            guest_call(sub_001A0A60,0);
        }
    }
}
static int mapmaker_consent_owner(uint32_t menu)
{
    return mapmaker_consent.active && menu==mp_leaf() && guest_writable(menu,0x190u) &&
        WORD_AT(menu+4u)==mapmaker_consent.storage && WORD_AT(menu+0x2cu)==mapmaker_consent.parent;
}
static void mapmaker_consent_back(void)
{
    GuestRegisters saved;save_registers(&saved);
    if(mapmaker_consent_owner(WORD_AT(g_esp+4u)))mapmaker_consent_answer(0);
    restore_registers(&saved);g_esp+=4u;
}
static void mapmaker_consent_select(void)
{
    GuestRegisters saved;save_registers(&saved);uint32_t menu=WORD_AT(g_esp+4u);
    if(mapmaker_consent_owner(menu) && WORD_AT(menu+0x18cu)<=(mapmaker_consent.offer.music_bytes?2u:1u))
        mapmaker_consent_answer((int)WORD_AT(menu+0x18cu));
    restore_registers(&saved);g_esp+=4u;
}
static void mapmaker_consent_action(unsigned slot,unsigned id,const char *label)
{
    char caption[96];snprintf(caption,sizeof caption,"\vs75%s\vs100",label);
    const uint32_t item=guest_call(sub_00079D60_gen,6,mapmaker_consent_text(slot,caption),id,0u,0u,MAP_CONSENT_SELECT,0u);
    /* Native size escapes participate in measurement and drawing. Keep their
     * lowercase command intact instead of applying the row's uppercase pass. */
    if(guest_writable(item,0x2cu))WORD_AT(item+0x28u)&=~0x2000u;
}
static void mapmaker_consent_build(void)
{
    GuestRegisters saved;save_registers(&saved);uint32_t menu=WORD_AT(g_esp+4u);char detail[96];
    guest_call(sub_00075B70,5,0xa000u,mapmaker_consent_text(0,"Accept custom map?"),bits(55.f),0u,MAP_CONSENT_BACK);
    guest_call(sub_00071B10,4,1u,bits(2.f),1u,1u);
    guest_call(sub_00071C50,1,0x26200u);
    snprintf(detail,sizeof detail,"%s (%u KB)",mapmaker_consent.offer.title,(mapmaker_consent.offer.map_bytes+1023u)/1024u);
    guest_call(sub_00079D60_gen,6,mapmaker_consent_text(1,detail),250u,0x32104u,0u,0u,0u);
    guest_call(sub_00079D60_gen,6,mapmaker_consent_text(2,"Match only. No save created."),251u,0x32104u,0u,0u,0u);
    if(mapmaker_consent.offer.music_bytes) {
        snprintf(detail,sizeof detail,"Music: %.32s (%u KB)",mapmaker_consent.offer.music_name,
            (mapmaker_consent.offer.music_bytes+1023u)/1024u);
        guest_call(sub_00079D60_gen,6,mapmaker_consent_text(5,detail),252u,0x32104u,0u,0u,0u);
        guest_call(sub_00079D60_gen,6,mapmaker_consent_text(6,"Optional music. Session only."),253u,0x32104u,0u,0u,0u);
    }
    mp_divider(menu,249u);
    mapmaker_consent_action(3u,0u,"DECLINE AND LEAVE");
    mapmaker_consent_action(4u,1u,mapmaker_consent.offer.music_bytes?"MAP ONLY - STANDARD MUSIC":"ACCEPT AND DOWNLOAD");
    if(mapmaker_consent.offer.music_bytes)mapmaker_consent_action(7u,2u,"MAP AND MUSIC");
    guest_call(sub_000771D0,1,menu);guest_call(sub_000770E0,2,menu,0u);
    restore_registers(&saved);g_esp+=4u;
}
static void mapmaker_consent_tick(void)
{
    PcNetworkMapOffer offer;int pending=pc_network_map_pending(&offer);
    if(mapmaker_consent.active) {
        if(!pending || memcmp(&offer,&mapmaker_consent.offer,sizeof offer))mapmaker_consent_close();
        else return;
    }
    if(!pending || WORD_AT(0x79094cu)!=101u || WORD_AT(0x76b140u)!=2u)return;
    const uint32_t leaf=mp_leaf();if(!leaf || !guest_writable(leaf,0x3cu))return;
    const uint32_t parent=WORD_AT(leaf+0x2cu),previous=WORD_AT(leaf+4u);
    if(!parent || !previous)return;
    if(!mapmaker_consent.storage) {
        mapmaker_consent.storage=xbox_HeapAlloc(16u+8u*128u,4u);
        if(!mapmaker_consent.storage)return;
        memset((void *)((uintptr_t)mapmaker_consent.storage+g_xbox_mem_offset),0,16u+8u*128u);
        WORD_AT(mapmaker_consent.storage)=MAP_CONSENT_BUILD;
    }
    GuestRegisters saved;save_registers(&saved);
    mapmaker_consent.parent=parent;mapmaker_consent.previous=previous;
    mapmaker_consent.offer=offer;mapmaker_consent.active=1;
    guest_call(sub_00079B70,2,parent,mapmaker_consent.storage);
    fprintf(stderr,"[mapmaker-network] asking guest to accept %s (%u bytes)\n",offer.title,offer.bytes);
    restore_registers(&saved);
}
