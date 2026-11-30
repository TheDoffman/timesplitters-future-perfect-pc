/* Exercise the production guest adapter and validator with owned guest memory.
 * The transport is a controlled peer; the codec has separate lossy-wire tests. */
#define TSFP_MAPMAKER_NETWORK 1
#define main unused_container_fixture_main
#include "mapmaker_container.c"
#undef main
void sub_00333700(void) {fake_marker=21;}
void sub_002FDF50(void) {fake_marker=22;}
#include "pc_mapmaker_validate.inc"

static unsigned offers,releases,ticks,install_requested,installed,install_failed;
static uint32_t context_epoch=17,last_generation,last_ip;
static int transport_ready;
static int prefix_allowed;
int pc_network_map_prefix_allowed(const void *data,unsigned bytes){(void)data;CHECK(bytes==0x8000u);return prefix_allowed;}
static unsigned char snapshot[MAPMAKER_CONTAINER_N];
static unsigned snapshot_bytes;
int pc_network_enabled(void){return (int)network;}
uint32_t pc_network_map_context(unsigned role,uint32_t ip)
{(void)role;(void)ip;return context_epoch;}
uint32_t pc_network_map_offer(uint32_t ip,const void *data,unsigned bytes)
{
    CHECK(ip && data && bytes<=sizeof snapshot);offers++;last_ip=ip;
    snapshot_bytes=bytes;memcpy(snapshot,data,bytes);return ++last_generation;
}
int pc_network_map_ready(uint32_t ip,uint32_t generation)
{return ip==last_ip && generation==last_generation?transport_ready:-2;}
int pc_network_map_matches(uint32_t ip,uint32_t generation,const void *data,unsigned bytes)
{return ip==last_ip && generation==last_generation && bytes==snapshot_bytes && !memcmp(snapshot,data,bytes);}
void pc_network_map_release(uint32_t ip,uint32_t generation)
{(void)ip;(void)generation;releases++;}
void pc_network_map_tick(void){ticks++;}
int pc_network_map_install(int (*install)(const void *,unsigned,void *),void *ctx)
{
    if(!install_requested)return 0;install_requested=0;
    int result=install(snapshot,snapshot_bytes,ctx);if(result)installed++;else install_failed++;
    return result?1:-1;
}
uint32_t pc_network_map_offer_music(uint32_t ip,const void *data,unsigned bytes,const char *name,const void *audio,unsigned audio_bytes)
{(void)name;(void)audio;CHECK(!audio_bytes);return pc_network_map_offer(ip,data,bytes);}
int pc_music_share(const void *map,unsigned bytes,void **audio,unsigned *audio_bytes,char name[64])
{(void)map;(void)bytes;*audio=NULL;*audio_bytes=0;name[0]=0;return 0;}
int pc_music_session_set(const char *name,const void *audio,unsigned bytes)
{(void)name;(void)audio;CHECK(!bytes);return 1;}
void pc_music_session_clear(void){}
int pc_network_map_prepare(PcNetworkMapOffer *offer,void **audio,unsigned *bytes)
{memset(offer,0,sizeof *offer);*audio=NULL;*bytes=0;return install_requested!=0;}
int pc_network_map_install_for(const PcNetworkMapOffer *offer,int (*install)(const void *,unsigned,void *),void *ctx)
{(void)offer;return pc_network_map_install(install,ctx);}
int main(void)
{
    g_xbox_mem_offset=(uintptr_t)memory;network=1;
    const uint32_t c=0x200000u,peer=0x774180u+2u*0x30cu,ip=0x0300007fu;
    mapmaker_container.buffer=c;
    WORD_AT(0x784014u)=c;WORD_AT(0x76b108u)=1;WORD_AT(0x76b140u)=1;
    WORD_AT(peer)=2;host(peer+0x34u)[0]=3;WORD_AT(0x66648cu+2u*16u)=ip;
    CHECK(mapmaker_network_peer_ip(peer)==ip); /* ready and connected flags */
    host(peer+0x34u)[0]=2;CHECK(!mapmaker_network_peer_ip(peer));
    host(peer+0x34u)[0]=3;
    make_map(c,0xffdcu,5);WORD_AT(c+16u+0x3dcu)=0x00c776f8u;seal(c);
    pc_mapmaker_network_frame(0);
    stack(0x35645au,5,peer,0x30u,c,0x8000u,1u);
    pc_mapmaker_container_net_send(fake_send);
    CHECK(g_esp==ED_STACK+4u && g_eax==1 && !sends && offers==1);
    CHECK(mapmaker_network_send[2].active && snapshot_bytes==0xffe0u);
    pc_mapmaker_network_frame(1);CHECK(mapmaker_network_send[2].active && !releases);
    transport_ready=1;uint32_t sp=g_esp,a=g_eax;
    pc_mapmaker_network_frame(1);
    CHECK(!mapmaker_network_send[2].active && releases==1 && g_esp==sp && g_eax==a);
    CHECK(call_args[0]==peer && call_args[1]==0x30 && call_args[2]==c && call_args[3]==0x8000u);
    /* Same-size content changes cannot release a stale prefix/tail pairing. */
    stack(0x3563b9u,5,peer,0x30u,c,0x8000u,1u);pc_mapmaker_container_net_send(fake_send);
    host(c+0x500u)[0]^=1;pc_mapmaker_network_frame(1);
    CHECK(mapmaker_network_send[2].active && !mapmaker_network_send[2].generation);
    pc_mapmaker_network_frame(1);CHECK(offers==3 && mapmaker_network_send[2].active);
    pc_mapmaker_network_frame(1);CHECK(!mapmaker_network_send[2].active);
    /* New session cancels all pending native sends. */
    transport_ready=0;stack(0x35645au,5,peer,0x30u,c,0x8000u,1u);
    pc_mapmaker_container_net_send(fake_send);context_epoch++;pc_mapmaker_network_frame(0);
    CHECK(!mapmaker_network_send[2].active);
    /* Validate an entire large document before touching the live container. */
    WORD_AT(0x76b140u)=2;WORD_AT(0x774040u)=2;
    stack(0x3555c9u,1,c);unsigned sent_before=sends;
    pc_mapmaker_container_net_receive(fake_send);CHECK(sends==sent_before && g_esp==ED_STACK+4u);
    prefix_allowed=1;stack(0x3555c9u,1,c);pc_mapmaker_container_net_receive(fake_send);CHECK(sends==sent_before+1u);
    make_map(c,MAPMAKER_CONTAINER_B-4u,9);WORD_AT(c+16u+0x3dcu)=0x00c776f8u;seal(c);
    snapshot_bytes=MAPMAKER_CONTAINER_B;memcpy(snapshot,host(c),snapshot_bytes);
    memset(host(c),0xaa,MAPMAKER_CONTAINER_N);install_requested=1;pc_mapmaker_network_frame(1);
    CHECK(installed==1 && !install_failed && !memcmp(host(c),snapshot,snapshot_bytes));
    CHECK(host(c+snapshot_bytes)[0]==0); /* old tail is cleared */
    memset(host(c),0xaa,MAPMAKER_CONTAINER_N);snapshot[0]=0;install_requested=1;
    pc_mapmaker_network_frame(1);CHECK(install_failed==1 && host(c)[0]==0xaa);
    snapshot[0]=0x67;memset(snapshot+12,0xff,4);install_requested=1;
    pc_mapmaker_network_frame(1);CHECK(install_failed==2 && host(c)[0]==0xaa);
    /* Expanded files are admitted by the size-tier reader in network mode. */
    make_map(c,0xffdcu,2);file_from(c,0xffe0u);
    CHECK(load()==1 && reads==2 && read_sizes[1]==0xffe0u);
    network=0;pc_mapmaker_network_frame(0);
    CHECK(!mapmaker_network_send[2].active && ticks);
    if(failures)return 1;
    puts("PASS: expanded map tier load, deferred native ACK, immutable snapshot, session reset, full 512KB validation and atomic install");return 0;
}
