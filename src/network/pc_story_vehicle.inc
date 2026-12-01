/* Vehicle gunners aim independently of their camera. Carry their native gun
   angles in the existing mounted-human look fields, then let native17CE00
   publish the received seat/body pose. No extra simulation or animation tick. */
#ifdef _WIN32
static uint32_t story_vehicle_gun(uint32_t context,uint32_t vehicle,unsigned seat,int occupied)
{
    if(!story_human_friendly_context(context) || !guest_writable(vehicle,0x2e8u) ||
       WORD_AT(vehicle+0x20u)!=0x400000u)return 0;
    const uint32_t body=WORD_AT(context+0x14u),data=WORD_AT(vehicle+0x7cu),owner=WORD_AT(body+0x2cu);
    if(!owner || !guest_writable(data,0x168u) || WORD_AT(data+0x140u)>4u || seat>=WORD_AT(data+0x140u))return 0;
    const uint32_t binding=data+0x70u+seat*0x34u,held=WORD_AT(binding),type=WORD_AT(binding+0x30u);
    if((held!=owner && (occupied || held)) || (type!=3u && type!=4u))return 0;
    const unsigned index=WORD_AT(binding+0x2cu),guns=WORD_AT(data+0x164u);
    if(!guns || guns>2u || index>=guns)return 0;
    const uint32_t gun=WORD_AT(data+0x144u+index*0x10u);
    if(!guest_writable(gun,0xdcu))return 0;
    const uint32_t entity=WORD_AT(gun),operator_body=WORD_AT(gun+0xd8u);
    if(!guest_writable(entity,0x80u) || WORD_AT(entity+0x7cu)!=gun ||
       (occupied && operator_body && operator_body!=body))return 0;
    /* Native17CE00 assigns the reciprocal seat but does not update gun+D8.
       That local-input pointer can name a previous operator after dismount. */
    return gun;
}
static int story_vehicle_angles(uint32_t gun,float *yaw,float *pitch)
{
    float limits[4];memcpy(limits,(const void *)((uintptr_t)(gun+0x34u)+g_xbox_mem_offset),sizeof limits);
    if(!isfinite(*yaw) || !isfinite(*pitch) || fabsf(*yaw)>360.f || fabsf(*pitch)>360.f)return 0;
    for(unsigned i=0;i<4u;i++)if(!isfinite(limits[i]))return 0;
    if(limits[0]>limits[1] || limits[2]>limits[3])return 0;
    if(limits[0]!=limits[1])*pitch=fmaxf(limits[0],fminf(limits[1],*pitch));
    if(limits[2]!=limits[3])*yaw=fmaxf(limits[2],fminf(limits[3],*yaw));
    return 1;
}
#endif
void pc_story_network_vehicle_heading(void (*original)(void))
{
#ifdef _WIN32
    uint32_t context=0,look[2];
    if(story_campaign_gameplay() && guest_writable(g_esp,12u)) {
        const uint32_t roster=WORD_AT(g_esp+8u),contexts=WORD_AT(0x7b0c48u);
        if(guest_writable(roster,0x104u) && WORD_AT(roster+0x100u)) {
            const unsigned slot=WORD_AT(roster+0x3cu);
            const uint32_t candidate=contexts+slot*0x1584u;
            if(slot<4u && guest_writable(candidate,0x118u) && WORD_AT(candidate+4u)<4u && WORD_AT(candidate+0x114u)==0x400u &&
               story_human_friendly_context(candidate)) {
                const uint32_t actor=WORD_AT(WORD_AT(candidate+0x14u)+0x7cu);
                const uint32_t token=WORD_AT(actor+0xc08u),pool=WORD_AT(0x72f5e8u);
                const uint32_t vehicle=pool+(token>>22)*0x2e8u;
                const unsigned seat=*(const uint8_t *)((uintptr_t)(actor+0xc0cu)+g_xbox_mem_offset);
                if(token && pool && guest_writable(vehicle,0x2e8u) && WORD_AT(vehicle+0x2cu)==token) {
                    const uint32_t gun=story_vehicle_gun(candidate,vehicle,seat,1);
                    if(gun) {
                        float yaw,pitch;memcpy(&yaw,(const void *)((uintptr_t)(gun+0x24u)+g_xbox_mem_offset),4u);
                        memcpy(&pitch,(const void *)((uintptr_t)(gun+0x1cu)+g_xbox_mem_offset),4u);
                        if(story_vehicle_angles(gun,&yaw,&pitch)) {
                            context=candidate;memcpy(look,(const void *)((uintptr_t)(context+0x100u)+g_xbox_mem_offset),8u);
                            memcpy((void *)((uintptr_t)(context+0x100u)+g_xbox_mem_offset),&yaw,4u);
                            memcpy((void *)((uintptr_t)(context+0x104u)+g_xbox_mem_offset),&pitch,4u);
                        }
                    }
                }
            }
        }
    }
#endif
    original();
#ifdef _WIN32
    if(context)memcpy((void *)((uintptr_t)(context+0x100u)+g_xbox_mem_offset),look,8u);
#endif
}
void pc_story_network_vehicle_received(uint32_t context,uint32_t vehicle,unsigned seat)
{
#ifdef _WIN32
    if(!story_campaign_gameplay() || !guest_writable(context,0x118u) || WORD_AT(context+4u)!=UINT32_MAX ||
       (WORD_AT(context+0x114u)!=2u && WORD_AT(context+0x114u)!=0x400u))return;
    const uint32_t gun=story_vehicle_gun(context,vehicle,seat,0);
    if(!gun)return;
    float yaw,pitch;memcpy(&yaw,(const void *)((uintptr_t)(context+0x100u)+g_xbox_mem_offset),4u);
    memcpy(&pitch,(const void *)((uintptr_t)(context+0x104u)+g_xbox_mem_offset),4u);
    if(!story_vehicle_angles(gun,&yaw,&pitch))return;
    memcpy((void *)((uintptr_t)(gun+0x24u)+g_xbox_mem_offset),&yaw,4u);
    memcpy((void *)((uintptr_t)(gun+0x1cu)+g_xbox_mem_offset),&pitch,4u);
    if(getenv("TSFP_STORY_TRACE")) {
        static unsigned observations;
        if(observations++<24u)fprintf(stderr,"[PC-STORY-VEHICLE-AIM] slot=%u seat=%u yaw=%.6f pitch=%.6f\n",WORD_AT(context),seat,yaw,pitch);
    }
#else
    (void)context;(void)vehicle;(void)seat;
#endif
}

void pc_story_network_vehicle_origin(void (*original)(void))
{
#ifdef _WIN32
    if(story_campaign_gameplay() && guest_writable(g_esp,8u) && WORD_AT(g_esp)==0x35bd41u) {
        const uint32_t entity=WORD_AT(g_esp+4u),record=pc_rigid_body_record(entity);
        if(record && WORD_AT(entity+0x20u)==0x400000u && (WORD_AT(record+0x1c0u)&0x8000u)) {
            extern void sub_00165A40(void);
            /* 35BB10 has passed native local-owner rejection and decoded the
               physical state. It then overwrites 165A40's origin with an
               unconditional center subtraction. Publish using its mode again. */
            guest_call(sub_00165A40,1u,WORD_AT(entity+0x80u));
        }
    }
#endif
    original();
}
