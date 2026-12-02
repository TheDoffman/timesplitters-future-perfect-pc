#ifndef TSFP_PC_CHAT_ROSTER_H
#define TSFP_PC_CHAT_ROSTER_H
#include "pc_online_roster.h"
#define PC_CHAT_ROSTER_MAGIC 0x31524354u
typedef struct PcChatPerson {uint32_t native_id,slot,team,peer;char name[32];} PcChatPerson;
typedef struct PcChatRoster {uint32_t magic,version,scene,tick,count,serial,local_id;PcChatPerson people[16];} PcChatRoster;
_Static_assert(sizeof(PcChatRoster)==796,"Host chat roster ABI");
static inline int pc_chat_roster_capture(PcChatRoster *out,void *ctx,PcRosterRead read)
{
    PcChatRoster next={0};uint32_t session,role,phase,play,pool,node;uint8_t config[0x60];
    if(!out || !read || !read(ctx,0x76b108u,&session,4) || !session ||
       !read(ctx,0x76b140u,&role,4) || role!=1 || !read(ctx,0x76b1a4u,&phase,4) || phase!=15 ||
       !read(ctx,0x7de30cu,&play,4) || play!=7 || !read(ctx,0x79094cu,&next.scene,4) || next.scene>100 ||
       !read(ctx,0x7de318u,&next.tick,4) || !read(ctx,0x7de400u,config,sizeof config) ||
       !config[0] || config[0]>16 || !read(ctx,0x7356d8u,&pool,4) || !pool || pool>UINT32_MAX-16u*0xea0u ||
       !read(ctx,0x774028u,&node,4) || !node || !read(ctx,node,&next.local_id,4) || next.local_id>=16)return 0;
    next.magic=PC_CHAT_ROSTER_MAGIC;next.version=1;
    for(unsigned slot=0;slot<config[0];slot++) {
        uint32_t owner,flags,native_id,name,team;
        if(!read(ctx,0x777244u+slot*0x124u,&owner,4) || !read(ctx,0x77728cu+slot*0x124u,&flags,4))return 0;
        if(!owner || !(flags&1u))continue;
        if(!read(ctx,owner,&native_id,4) || native_id>=16 || !read(ctx,pool+slot*0xea0u+0x70u,&name,4) ||
           !read(ctx,pool+slot*0xea0u+0x84u,&team,4))continue;
        PcChatPerson *p=&next.people[next.count++];p->native_id=native_id;p->slot=slot;
        p->team=(config[0x58]&1u) && team<4?team+1:0;
        uint8_t ip[4];
        if(read(ctx,0x66648cu+native_id*16u,ip,4) && ip[0]==10 && ip[1]==254 && ip[2]==0 && ip[3] && ip[3]<255)p->peer=ip[3];
        pc_roster_text(ctx,read,name,p->name,sizeof p->name);
        for(unsigned i=0;p->name[i];i++)if((unsigned char)p->name[i]>=127 && (unsigned char)p->name[i]<160)p->name[i]=' ';
    }
    *out=next;return 1;
}
int pc_online_menu_publish_chat_roster(PcChatRoster *roster);
#endif
