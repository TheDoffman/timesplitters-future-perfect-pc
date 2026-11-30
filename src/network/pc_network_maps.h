#ifndef TSFP_PC_NETWORK_MAPS_H
#define TSFP_PC_NETWORK_MAPS_H
#include <stdint.h>
#include <stddef.h>
typedef struct PcNetworkMapProgress {unsigned sending,receiving,percent,failed;} PcNetworkMapProgress;
typedef struct PcNetworkMapOffer {
    uint32_t epoch,generation,bytes,crc,map_bytes,music_bytes;
    char title[32],music_name[64];unsigned char music_sha256[32];
} PcNetworkMapOffer;
/* Approval is scoped to this exact offer and session. No body is accepted first. */
int pc_network_map_pending(PcNetworkMapOffer *offer);
int pc_network_map_decide(const PcNetworkMapOffer *offer,int accept);
/* The original native map message must match an approved, installed document. */
int pc_network_map_prefix_allowed(const void *data,unsigned bytes);
uint32_t pc_network_map_context(unsigned role,uint32_t host_ip);
uint32_t pc_network_map_offer(uint32_t peer_ip,const void *data,unsigned bytes);
uint32_t pc_network_map_offer_music(uint32_t peer_ip,const void *data,unsigned bytes,
    const char *name,const void *audio,unsigned audio_bytes);
/* Copies verified audio for preparation outside the transport lock. Caller frees it. */
int pc_network_map_prepare(PcNetworkMapOffer *offer,void **audio,unsigned *bytes);
int pc_network_map_install_for(const PcNetworkMapOffer *offer,
    int (*install)(const void *,unsigned,void *),void *ctx);
/* -2 retired, -1 refused/timed out, 0 pending, 1 installed by the receiver. */
int pc_network_map_ready(uint32_t peer_ip,uint32_t generation);
int pc_network_map_matches(uint32_t peer_ip,uint32_t generation,const void *data,unsigned bytes);
void pc_network_map_release(uint32_t peer_ip,uint32_t generation);
/* Callback runs synchronously on the guest thread under the transport lock;
 * it must only validate/copy memory and must not call network/guest functions. */
int pc_network_map_install(int (*install)(const void *,unsigned,void *),void *ctx);
void pc_network_map_tick(void);
PcNetworkMapProgress pc_network_map_progress(void);
#endif
