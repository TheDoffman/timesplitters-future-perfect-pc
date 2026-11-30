#ifndef TSFP_PC_MAP_MUSIC_H
#define TSFP_PC_MAP_MUSIC_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Sharing has its own bound; the local music library can hold larger tracks. */
#define PC_MAP_MUSIC_MAX (64u*1024u*1024u)
#define PC_MAP_MUSIC_NAME 64u
static inline uint32_t pc_mm_word(const unsigned char *p)
{return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static inline int pc_mm_lower(int c){return c>='A' && c<='Z'?c+32:c;}
static inline int pc_mm_name(const char *name)
{
    if(!name || name[0]=='.')return 0;size_t n=0;
    while(n<PC_MAP_MUSIC_NAME && name[n]) {
        unsigned c=(unsigned char)name[n++];if(c<32u || c==127u || c=='/' || c=='\\' || c==':')return 0;
    }
    if(n<5u || n>=PC_MAP_MUSIC_NAME || name[n-4]!='.')return 0;
    return (pc_mm_lower(name[n-3])=='w' && pc_mm_lower(name[n-2])=='a' && pc_mm_lower(name[n-1])=='v') ||
           (pc_mm_lower(name[n-3])=='m' && pc_mm_lower(name[n-2])=='p' && name[n-1]=='3');
}
/* Same first-reference rule as the existing MapMaker music player. */
static inline int pc_mm_map_name(const void *data,unsigned bytes,char out[PC_MAP_MUSIC_NAME])
{
    const unsigned char *p=(const unsigned char *)data;memset(out,0,PC_MAP_MUSIC_NAME);
    if(!p || bytes<32u || pc_mm_word(p)!=0xc77667u || pc_mm_word(p+4)!=0x12du ||
       pc_mm_word(p+8)!=0xc77668u || pc_mm_word(p+12)<16u || p[30]!=255u || p[31]!=255u)return 0;
    unsigned offset=8;
    while(offset<=bytes-8u) {
        unsigned tag=pc_mm_word(p+offset),n=pc_mm_word(p+offset+4u);
        if(tag==0xc7766au)return 0;
        if(n>bytes-offset-8u)return 0;
        if(tag==0xc776f7u) {
            const unsigned char *v=p+offset+8u;
            if(n<0x44u || v[0]!=1u || v[1] || !v[2] || v[2]>=PC_MAP_MUSIC_NAME || v[3] ||
               memchr(v+4,0,v[2]) || v[4u+v[2]])return 0;
            memcpy(out,v+4,v[2]);if(pc_mm_name(out))return 1;
            memset(out,0,PC_MAP_MUSIC_NAME);return 0;
        }
        offset+=8u+n;
    }
    return 0;
}
static inline int pc_mm_audio(const char *name,const void *data,unsigned bytes)
{
    const unsigned char *p=(const unsigned char *)data;
    if(!pc_mm_name(name) || !p || !bytes || bytes>PC_MAP_MUSIC_MAX)return 0;
    size_t n=strlen(name);
    if(pc_mm_lower(name[n-1])=='v')return bytes>=12u && !memcmp(p,"RIFF",4) && !memcmp(p+8,"WAVE",4);
    return bytes>=3u && (!memcmp(p,"ID3",3) || (p[0]==0xffu && (p[1]&0xe0u)==0xe0u));
}
static inline uint32_t pc_mm_rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32u-n));}
static inline void pc_mm_sha_block(uint32_t h[8],const unsigned char *p)
{
    static const uint32_t k[64]={
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
    uint32_t w[64];
    for(unsigned i=0;i<16u;i++)w[i]=(uint32_t)p[4*i]<<24|(uint32_t)p[4*i+1]<<16|(uint32_t)p[4*i+2]<<8|p[4*i+3];
    for(unsigned i=16;i<64u;i++) {
        uint32_t a=w[i-15],b=w[i-2];
        w[i]=w[i-16]+(pc_mm_rotr(a,7)^pc_mm_rotr(a,18)^(a>>3))+w[i-7]+(pc_mm_rotr(b,17)^pc_mm_rotr(b,19)^(b>>10));
    }
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
    for(unsigned i=0;i<64u;i++) {
        uint32_t t=z+(pc_mm_rotr(e,6)^pc_mm_rotr(e,11)^pc_mm_rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        uint32_t u=(pc_mm_rotr(a,2)^pc_mm_rotr(a,13)^pc_mm_rotr(a,22))+((a&b)^(a&c)^(b&c));
        z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
}
static inline void pc_mm_sha256(const void *data,size_t bytes,unsigned char out[32])
{
    uint32_t h[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    const unsigned char *p=(const unsigned char *)data;size_t left=bytes;
    while(left>=64u){pc_mm_sha_block(h,p);p+=64;left-=64;}
    unsigned char tail[128]={0};if(left)memcpy(tail,p,left);tail[left]=0x80;
    unsigned n=left<56u?64u:128u;uint64_t bits=(uint64_t)bytes*8u;
    for(unsigned i=0;i<8u;i++)tail[n-1u-i]=(unsigned char)(bits>>(8u*i));
    pc_mm_sha_block(h,tail);if(n==128u)pc_mm_sha_block(h,tail+64);
    for(unsigned i=0;i<8u;i++)for(unsigned j=0;j<4u;j++)out[4u*i+j]=(unsigned char)(h[i]>>(24u-8u*j));
}
#endif
