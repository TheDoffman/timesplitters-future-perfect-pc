#ifndef TSFP_PC_ONLINE_MAP_H
#define TSFP_PC_ONLINE_MAP_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef int (*PcOnlineMapRead)(void *,uint32_t,void *,size_t);
static inline uint32_t pc_online_map_word(const unsigned char *p)
{return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
/* Read only the map title, never a saved path. Malformed/unavailable documents
 * retain the native generic MapMaker name. All address arithmetic is bounded. */
static inline int pc_online_map_name(void *ctx,PcOnlineMapRead read,uint32_t base,char *out,size_t capacity)
{
    unsigned char header[8],name[32];const uint32_t maximum=0x7ffe0u;
    if(!out || !capacity)return 0;out[0]=0;
    if(!base || base>UINT32_MAX-maximum || !read || !read(ctx,base,header,8) ||
       pc_online_map_word(header)!=0xc77667u || pc_online_map_word(header+4)!=0x12du)return 0;
    uint32_t offset=8;
    for(unsigned steps=0;steps<0x10000u;steps++) {
        if(offset>maximum-8u || !read(ctx,base+offset,header,8))return 0;
        uint32_t tag=pc_online_map_word(header),bytes=pc_online_map_word(header+4);
        if(tag==0xc7766au)return 0;
        if(bytes>maximum-offset-8u)return 0;
        if(tag==0xc77668u) {
            if(bytes<0x82u || !read(ctx,base+offset+8u+0x62u,name,32) || !memchr(name,0,32) || !name[0])return 0;
            size_t n=0;while(n<31u && name[n] && n+1u<capacity) {
                out[n]=name[n]>=32u && name[n]!=127u?(char)name[n]:'?';n++;
            }
            while(n && out[n-1]==' ')n--;out[n]=0;return n!=0;
        }
        offset+=8u+bytes;
    }
    return 0;
}
#endif
