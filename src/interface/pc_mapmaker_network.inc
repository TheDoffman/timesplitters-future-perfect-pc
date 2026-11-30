/* Large maps travel on the bounded shared desktop extension. The stock 32KB
 * prefix and native map ACK are released only after the guest has installed
 * the complete validated document. The original readiness protocol stays in
 * charge of entering the world. No saved files are created or replaced. */
#if defined(TSFP_MAPMAKER_NETWORK)
#include "network/pc_network.h"
#include "pc_music_session.h"
static int mapmaker_validate_network(uint32_t container,unsigned bytes);
typedef struct MapMakerNetworkSend {
    unsigned active,bytes;uint32_t epoch,ip,generation,args[5];
    void (*original)(void);
} MapMakerNetworkSend;
static MapMakerNetworkSend mapmaker_network_send[16];
static uint32_t mapmaker_network_epoch,mapmaker_network_stage;
static unsigned char *mapmaker_music_snapshot;
static unsigned mapmaker_music_snapshot_bytes;
static uint32_t mapmaker_network_offer(uint32_t ip,const void *data,unsigned bytes)
{
    int changed=!mapmaker_music_snapshot || bytes!=mapmaker_music_snapshot_bytes || memcmp(data,mapmaker_music_snapshot,bytes);
    void *audio=NULL;unsigned audio_bytes=0;char name[64]={0};
    if(changed) {
        free(mapmaker_music_snapshot);mapmaker_music_snapshot=(unsigned char *)malloc(bytes);
        mapmaker_music_snapshot_bytes=0;
        if(mapmaker_music_snapshot) {memcpy(mapmaker_music_snapshot,data,bytes);mapmaker_music_snapshot_bytes=bytes;}
        pc_music_share(data,bytes,&audio,&audio_bytes,name);
    }
    uint32_t generation=pc_network_map_offer_music(ip,data,bytes,name,audio,audio_bytes);
    free(audio);return generation;
}
void pc_mapmaker_container_net_receive(void (*original)(void))
{
    const uint32_t data=WORD_AT(g_esp+4u);
    if(WORD_AT(0x76b140u)==2u && pc_network_enabled() &&
       (!guest_writable(data,0x8000u) || !pc_network_map_prefix_allowed(
            (const void *)((uintptr_t)data+g_xbox_mem_offset),0x8000u))) {
        g_eax=0;MAPMAKER_GUEST_RET();return;
    }
    original();
}
static uint32_t mapmaker_network_peer_ip(uint32_t peer)
{
    if(peer<0x774180u || peer>=0x774180u+16u*0x30cu || (peer-0x774180u)%0x30cu ||
       !guest_writable(peer,0x35u))return 0;
    unsigned index=(peer-0x774180u)/0x30cu;
    /* Native 355130/355920 test bit zero: a ready peer also has bit one set. */
    if(WORD_AT(peer)!=index || !(*(uint8_t *)((uintptr_t)peer+0x34u+g_xbox_mem_offset)&1u))return 0;
    return WORD_AT(0x66648cu+index*16u);
}
static int mapmaker_network_queue(void (*original)(void),unsigned bytes)
{
    uint32_t peer=WORD_AT(g_esp+4u),ip=mapmaker_network_peer_ip(peer);
    if(!mapmaker_network_epoch || WORD_AT(0x76b140u)!=1u || !ip ||
       WORD_AT(g_esp+12u)!=mapmaker_container.buffer ||
       bytes>MAPMAKER_CONTAINER_B || bytes<24u)return 0;
    unsigned slot=(peer-0x774180u)/0x30cu;
    MapMakerNetworkSend *p=&mapmaker_network_send[slot];
    if(p->active && p->epoch==mapmaker_network_epoch && p->ip==ip)return 1;
    memset(p,0,sizeof *p);p->active=1;p->epoch=mapmaker_network_epoch;p->ip=ip;
    p->bytes=bytes;p->original=original;
    for(unsigned i=0;i<5u;i++)p->args[i]=WORD_AT(g_esp+4u+i*4u);
    p->generation=mapmaker_network_offer(ip,(const void *)((uintptr_t)p->args[2]+g_xbox_mem_offset),bytes);
    fprintf(stderr,"[mapmaker-network] queued %u bytes for peer %u\n",bytes,slot);
    return 1;
}
static int mapmaker_network_install(const void *data,unsigned bytes,void *ctx)
{
    (void)ctx;
    uint32_t destination=WORD_AT(0x784014u);
    if(!data || bytes>MAPMAKER_CONTAINER_B ||
       (destination && destination!=mapmaker_container.buffer))return 0;
    if(!mapmaker_network_stage)mapmaker_network_stage=xbox_ContiguousAlloc(MAPMAKER_CONTAINER_N,0x1000u);
    if(!mapmaker_network_stage || !guest_writable(mapmaker_network_stage,MAPMAKER_CONTAINER_N))return 0;
    void *stage=(void *)((uintptr_t)mapmaker_network_stage+g_xbox_mem_offset);
    memset(stage,0,MAPMAKER_CONTAINER_N);memcpy(stage,data,bytes);
    if(!mapmaker_validate_network(mapmaker_network_stage,bytes) || memcmp(stage,data,bytes)) {
        fprintf(stderr,"[mapmaker-network] received map refused by validator\n");return 0;
    }
    if(!destination) {
        if(!mapmaker_container.buffer)mapmaker_container.buffer=xbox_ContiguousAlloc(
            MAPMAKER_CONTAINER_N+MAPMAKER_CONTAINER_SCRATCH,0x1000u);
        destination=mapmaker_container.buffer;
    }
    if(!destination || !guest_writable(destination,MAPMAKER_CONTAINER_N+MAPMAKER_CONTAINER_SCRATCH))return 0;
    memcpy((void *)((uintptr_t)destination+g_xbox_mem_offset),stage,MAPMAKER_CONTAINER_N);
    WORD_AT(0x784014u)=destination;
    fprintf(stderr,"[mapmaker-network] installed complete map: %u bytes\n",bytes);return 1;
}
void pc_mapmaker_network_frame(int after)
{
    unsigned role=WORD_AT(0x76b140u);uint32_t host_ip=0;
    if(!WORD_AT(0x76b108u) || !pc_network_enabled() || (role!=1u && role!=2u))role=0;
    if(role==2u) {
        unsigned host=WORD_AT(0x774040u);
        if(host>=16u)role=0;else host_ip=WORD_AT(0x66648cu+host*16u);
    }
    uint32_t epoch=pc_network_map_context(role,host_ip);
    if(epoch!=mapmaker_network_epoch || !role) {
        memset(mapmaker_network_send,0,sizeof mapmaker_network_send);mapmaker_network_epoch=epoch;
        free(mapmaker_music_snapshot);mapmaker_music_snapshot=NULL;mapmaker_music_snapshot_bytes=0;
        pc_music_session_clear();
    }
    if(!after || !role)return;
    if(role==2u) {
        PcNetworkMapOffer offer;void *audio=NULL;unsigned bytes=0;
        if(pc_network_map_prepare(&offer,&audio,&bytes)) {
            /* Files and player lifetime stay outside the network lock. If cache
             * creation fails, use stock music while retaining the approved map. */
            if(!pc_music_session_set(offer.music_name,audio,bytes))
                pc_music_session_set(offer.music_name,NULL,0);
            free(audio);
            if(pc_network_map_install_for(&offer,mapmaker_network_install,NULL)<=0)pc_music_session_clear();
        }
    }
    pc_network_map_tick();
    if(role!=1u)return;
    for(unsigned i=0;i<16u;i++) {
        MapMakerNetworkSend *p=&mapmaker_network_send[i];if(!p->active)continue;
        uint32_t data=WORD_AT(0x784014u),used=mapmaker_container_used(data);
        if(p->epoch!=epoch || mapmaker_network_peer_ip(p->args[0])!=p->ip ||
           p->args[2]!=data || !used || used+4u>MAPMAKER_CONTAINER_B) {
            pc_network_map_release(p->ip,p->generation);p->active=0;continue;
        }
        if(p->bytes!=used+4u) {
            pc_network_map_release(p->ip,p->generation);p->generation=0;p->bytes=used+4u;
        }
        int ready=p->generation?pc_network_map_ready(p->ip,p->generation):-2;
        if(ready==-2) {
            p->generation=mapmaker_network_offer(p->ip,(const void *)((uintptr_t)data+g_xbox_mem_offset),p->bytes);
            continue;
        }
        if(ready<=0)continue;
        /* A selected-map change must not release a different prefix over a
         * previously installed tail. Offering changed bytes retires all peers. */
        if(!pc_network_map_matches(p->ip,p->generation,(const void *)((uintptr_t)data+g_xbox_mem_offset),p->bytes)) {
            pc_network_map_release(p->ip,p->generation);p->generation=0;continue;
        }
        GuestRegisters saved;save_registers(&saved);
        guest_call(p->original,5,p->args[0],p->args[1],p->args[2],p->args[3],p->args[4]);
        restore_registers(&saved);
        pc_network_map_release(p->ip,p->generation);
        fprintf(stderr,"[mapmaker-network] released native map prefix for peer %u\n",i);
        p->active=0;
    }
}
#else
/* Display-only builds retain the native behavior without a desktop transport. */
void pc_mapmaker_container_net_receive(void (*original)(void)){original();}
void pc_mapmaker_network_frame(int after){(void)after;}
#endif
