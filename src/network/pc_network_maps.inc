/* Included by the shared LAN/Online transport, after send_packet. */
#include "pc_map_transfer.h"
#include "pc_online_map.h"
typedef struct PcMapBlob {const unsigned char *data;unsigned bytes;} PcMapBlob;
static int map_blob_read(void *context,uint32_t address,void *out,size_t bytes)
{
    const PcMapBlob *b=(const PcMapBlob *)context;
    if(!address || address-1u>b->bytes || bytes>b->bytes-(address-1u))return 0;
    memcpy(out,b->data+address-1u,bytes);return 1;
}
static void map_blob_title(const void *data,unsigned bytes,char title[32])
{
    PcMapBlob b={(const unsigned char *)data,bytes};memset(title,0,32);
    if(!pc_online_map_name(&b,map_blob_read,1u,title,32u))memcpy(title,"Custom map",11);
}
typedef struct PcMapTarget {uint32_t ip,generation;PcMapSender sender;} PcMapTarget;
static PcMapDocument map_document;
static PcMapReceiver map_receiver;
static PcMapTarget map_targets[16];
static unsigned map_role,map_cursor;
static uint32_t map_host_ip,map_generation;
static uint32_t map_epoch;
static unsigned char map_key[8];
static void map_reset(void)
{
    pc_map_document_clear(&map_document);pc_map_receiver_clear(&map_receiver);
    memset(map_targets,0,sizeof map_targets);memset(map_key,0,sizeof map_key);
    map_role=map_cursor=0;map_host_ip=map_generation=0;
    if(!++map_epoch)++map_epoch;
}
uint32_t pc_network_map_context(unsigned role,uint32_t host_ip)
{
    unsigned char key[8]={0};int valid=0;
    net_lock(&network_lock);
    if(role==1u && local_session_registered){memcpy(key,local_session_id,8);valid=1;}
    if(role==2u && host_ip)for(unsigned i=0;i<peer_count;i++)if(peers[i].ip==host_ip) {
        memcpy(key,peers[i].key,8);valid=1;break;
    }
    if(!valid)role=0;
    if(role!=map_role || (role==2u && host_ip!=map_host_ip) || memcmp(key,map_key,8)) {
        map_reset();map_role=role;map_host_ip=role==2u?host_ip:0;memcpy(map_key,key,8);
        fprintf(stderr,"[map-transfer] context role %u epoch %u\n",map_role,map_epoch);
    }
    uint32_t result=map_epoch;net_unlock(&network_lock);return result;
}
uint32_t pc_network_map_offer_music(uint32_t ip,const void *data,unsigned bytes,
    const char *name,const void *audio,unsigned audio_bytes)
{
    uint32_t result=0;net_lock(&network_lock);
    if(!initialized || map_role!=1u || !local_session_registered || !ip || ip==local_ip ||
       !data || !bytes || bytes>PC_MAP_MAX)goto done;
    /* The native host roster authorizes offers. A joining guest need not have
     * gone through XNetXnAddrToInAddr on the host; that cache is authoritative
     * for the guest's host key, not the host's connected-player roster. */
    if(!map_document.data || map_document.map_bytes!=bytes || memcmp(map_document.data,data,bytes)) {
        if(!pc_map_document_set(&map_document,data,bytes,1u))goto done;
        map_blob_title(data,bytes,map_document.title);
        if(audio_bytes && !pc_map_document_music(&map_document,name,audio,audio_bytes)) {
            pc_map_document_clear(&map_document);goto done;
        }
        if(!audio_bytes)pc_mm_map_name(data,bytes,map_document.music_name);
        memset(map_targets,0,sizeof map_targets);
    }
    unsigned slot;for(slot=0;slot<16u;slot++)if(map_targets[slot].ip==ip)break;
    if(slot==16u)for(slot=0;slot<16u;slot++)if(!map_targets[slot].ip)break;
    if(slot==16u)goto done;
    if(!++map_generation)++map_generation;
    memset(&map_targets[slot],0,sizeof map_targets[slot]);
    map_targets[slot].ip=ip;map_targets[slot].generation=map_generation;result=map_generation;
    fprintf(stderr,"[map-transfer] offered %u bytes generation %u\n",bytes,result);
done:net_unlock(&network_lock);return result;
}
uint32_t pc_network_map_offer(uint32_t ip,const void *data,unsigned bytes)
{return pc_network_map_offer_music(ip,data,bytes,NULL,NULL,0);}
int pc_network_map_ready(uint32_t ip,uint32_t generation)
{
    int result=-2;net_lock(&network_lock);
    if(map_role==1u)for(unsigned i=0;i<16u;i++)if(map_targets[i].ip==ip && map_targets[i].generation==generation) {
        result=map_targets[i].sender.failed?-1:map_targets[i].sender.done?1:0;break;
    }
    net_unlock(&network_lock);return result;
}
int pc_network_map_matches(uint32_t ip,uint32_t generation,const void *data,unsigned bytes)
{
    int result=0;net_lock(&network_lock);
    if(map_role==1u && data && map_document.data && bytes==map_document.map_bytes &&
       !memcmp(data,map_document.data,bytes))
        for(unsigned i=0;i<16u;i++)if(map_targets[i].ip==ip && map_targets[i].generation==generation &&
            map_targets[i].sender.done && !map_targets[i].sender.failed){result=1;break;}
    net_unlock(&network_lock);return result;
}
void pc_network_map_release(uint32_t ip,uint32_t generation)
{
    net_lock(&network_lock);
    for(unsigned i=0;i<16u;i++)if(map_targets[i].ip==ip && map_targets[i].generation==generation)
        memset(&map_targets[i],0,sizeof map_targets[i]);
    net_unlock(&network_lock);
}
int pc_network_map_install_for(const PcNetworkMapOffer *offer,int (*install)(const void *,unsigned,void *),void *ctx)
{
    int result=0;net_lock(&network_lock);
    if(map_role==2u && map_receiver.ready && !map_receiver.committed && !map_receiver.failed &&
       (!offer || (offer->epoch==map_epoch && offer->generation==map_receiver.document.generation))) {
        char title[32];map_blob_title(map_receiver.document.data,map_receiver.document.map_bytes,title);
        result=!memcmp(title,map_receiver.document.title,32) && install &&
            install(map_receiver.document.data,map_receiver.document.map_bytes,ctx)?1:-1;
        if(result>0)map_receiver.committed=1;else map_receiver.failed=1;
        map_receiver.dirty=1;
    }
    net_unlock(&network_lock);return result;
}
int pc_network_map_install(int (*install)(const void *,unsigned,void *),void *ctx)
{return pc_network_map_install_for(NULL,install,ctx);}
static void map_offer_copy(PcNetworkMapOffer *offer)
{
    memset(offer,0,sizeof *offer);offer->epoch=map_epoch;
    const PcMapDocument *d=&map_receiver.document;
    offer->generation=d->generation;offer->bytes=d->bytes;offer->crc=d->crc;
    offer->map_bytes=d->map_bytes;offer->music_bytes=d->bytes-d->map_bytes;
    memcpy(offer->title,d->title,32);memcpy(offer->music_name,d->music_name,64);
    memcpy(offer->music_sha256,d->music_sha256,32);
}
int pc_network_map_pending(PcNetworkMapOffer *offer)
{
    int pending=0;if(!offer)return 0;memset(offer,0,sizeof *offer);net_lock(&network_lock);
    if(map_role==2u && map_receiver.document.generation && !map_receiver.decision) {
        map_offer_copy(offer);pending=1;
    }
    net_unlock(&network_lock);return pending;
}
int pc_network_map_prepare(PcNetworkMapOffer *offer,void **audio,unsigned *bytes)
{
    int result=0;*audio=NULL;*bytes=0;net_lock(&network_lock);
    if(map_role==2u && map_receiver.ready && !map_receiver.committed && !map_receiver.failed) {
        map_offer_copy(offer);result=1;
        if(map_receiver.decision==2) {
            *bytes=offer->music_bytes;*audio=malloc(*bytes);
            if(*audio)memcpy(*audio,map_receiver.document.data+offer->map_bytes,*bytes);
            else {map_receiver.failed=map_receiver.dirty=1;result=0;}
        }
    }
    net_unlock(&network_lock);return result;
}
int pc_network_map_prefix_allowed(const void *data,unsigned bytes)
{
    int result=0;net_lock(&network_lock);
    unsigned prefix=map_receiver.document.map_bytes;
    if(prefix>0x8000u)prefix=0x8000u;
    if(map_role==2u && map_receiver.decision>0 && map_receiver.committed && !map_receiver.failed &&
       map_receiver.document.data && data && prefix && bytes>=prefix)
        result=!memcmp(data,map_receiver.document.data,prefix);
    net_unlock(&network_lock);return result;
}
int pc_network_map_decide(const PcNetworkMapOffer *offer,int accept)
{
    int result=0;if(!offer || accept<0 || accept>2)return 0;net_lock(&network_lock);
    PcNetworkMapOffer current;map_offer_copy(&current);
    if(map_role==2u && !map_receiver.decision && offer->epoch==map_epoch &&
       offer->generation==map_receiver.document.generation && offer->bytes==map_receiver.document.bytes &&
       !memcmp(offer,&current,sizeof current) && (accept!=2 || current.music_bytes)) {
        map_receiver.decision=accept?accept:-1;map_receiver.dirty=1;result=1;
        fprintf(stderr,"[map-transfer] guest %s generation %u\n",accept?"accepted":"declined",offer->generation);
    }
    net_unlock(&network_lock);return result;
}
static int map_control(const struct sockaddr_in *address,const unsigned char *data,int bytes)
{
    if(bytes<8 || memcmp(data,"TSFMAP2",8))return 0;
    if(bytes<0 || !pc_map_packet_valid(data,(size_t)bytes,map_key))return 1;
    const uint32_t ip=address->sin_addr.s_addr;uint64_t now=net_milliseconds();
    if(map_role==2u && ip==map_host_ip) {
        for(unsigned i=0;i<peer_count;i++)if(peers[i].ip==ip && !memcmp(peers[i].key,map_key,8)) {
            pc_map_receiver_receive(&map_receiver,data,(size_t)bytes,now,map_key);break;
        }
    } else if(map_role==1u)for(unsigned i=0;i<16u;i++)if(map_targets[i].ip==ip) {
        PcMapDocument d=map_document;d.generation=map_targets[i].generation;
        pc_map_sender_receive(&d,&map_targets[i].sender,data,(size_t)bytes,now,map_key);break;
    }
    return 1;
}
static void map_send(uint32_t ip,const unsigned char *data,unsigned bytes,unsigned *budget)
{
    struct sockaddr_in to={0};to.sin_family=AF_INET;to.sin_addr.s_addr=ip;
    for(unsigned i=0;i<MAX_SOCKETS && *budget;i++)if(sockets[i].socket!=INVALID_SOCKET && sockets[i].port) {
        to.sin_port=htons((uint16_t)sockets[i].port);
        send_packet(&sockets[i],(const char *)data,(int)bytes,0,&to);--*budget;
    }
}
void pc_network_map_tick(void)
{
    unsigned char packet[PC_MAP_PACKET];unsigned budget=64u;net_lock(&network_lock);
    if(!initialized)goto done;
    uint64_t now=net_milliseconds();
    if(map_role==2u) {
        unsigned bytes=pc_map_receiver_reply(&map_receiver,map_key,packet);
        if(bytes)map_send(map_host_ip,packet,bytes,&budget);
    } else if(map_role==1u) {
        /* One packet per peer per pass; socket copies count against the same
         * total frame budget, so many joining players cannot flood a frame. */
        for(unsigned n=0;n<64u && budget;n++) {
            PcMapTarget *peer=&map_targets[map_cursor++%16u];if(!peer->ip)continue;
            PcMapDocument d=map_document;d.generation=peer->generation;
            unsigned bytes=pc_map_sender_packet(&d,&peer->sender,now,map_key,packet);
            if(bytes)map_send(peer->ip,packet,bytes,&budget);
        }
    }
done:net_unlock(&network_lock);
}
PcNetworkMapProgress pc_network_map_progress(void)
{
    PcNetworkMapProgress p={0};net_lock(&network_lock);
    if(map_role==2u && map_receiver.document.data) {
        p.receiving=!map_receiver.committed && !map_receiver.failed;p.failed=map_receiver.failed;
        p.percent=map_receiver.received*100u/pc_map_parts(pc_map_selected_bytes(&map_receiver.document,(unsigned)map_receiver.decision));
    } else if(map_role==1u) {
        unsigned minimum=100u;
        for(unsigned i=0;i<16u;i++)if(map_targets[i].ip) {
            const PcMapSender *s=&map_targets[i].sender;unsigned seen=0,parts=pc_map_parts(pc_map_selected_bytes(&map_document,s->accepted));
            for(unsigned j=0;j<parts;j++)seen+=(unsigned)pc_map_seen(s->seen,j);
            unsigned percent=seen*100u/parts;if(percent<minimum)minimum=percent;
            p.failed|=s->failed;p.sending|=!s->done && !s->failed;
        }
        p.percent=minimum;
    }
    net_unlock(&network_lock);return p;
}
