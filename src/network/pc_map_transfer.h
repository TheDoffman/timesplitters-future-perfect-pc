#ifndef TSFP_PC_MAP_TRANSFER_H
#define TSFP_PC_MAP_TRANSFER_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "pc_map_music.h"

/* Bounded optional map/music extension. Session/peer admission belongs to the transport;
 * this codec never receives guest pointers or writes a saved map. */
#define PC_MAP_MAX 0x80000u
#define PC_MAP_WIRE_MAX (PC_MAP_MAX+PC_MAP_MUSIC_MAX)
#define PC_MAP_CHUNK 1024u
#define PC_MAP_PARTS (PC_MAP_WIRE_MAX/PC_MAP_CHUNK)
#define PC_MAP_SEEN_BYTES (PC_MAP_PARTS/8u)
#define PC_MAP_BITS 8u /* one 64-part selective acknowledgment, below the MTU */
#define PC_MAP_OFFER_BYTES 132u
#define PC_MAP_HEADER 40u
#define PC_MAP_PACKET (PC_MAP_HEADER+PC_MAP_CHUNK)
#define PC_MAP_WINDOW 64u
#define PC_MAP_RETRY 200u
#define PC_MAP_TIMEOUT 30000u
enum {PC_MAP_DATA=1,PC_MAP_ACK,PC_MAP_COMPLETE,PC_MAP_REFUSED,PC_MAP_OFFER,PC_MAP_ACCEPT};
typedef struct PcMapDocument {
    unsigned char *data;
    uint32_t generation,bytes,crc;
    uint32_t map_bytes;
    char title[32];
    char music_name[PC_MAP_MUSIC_NAME];
    unsigned char music_sha256[32];
} PcMapDocument;
typedef struct PcMapSender {
    unsigned char seen[PC_MAP_SEEN_BYTES];
    uint64_t sent[PC_MAP_PARTS],started,progress;
    unsigned cursor,first,done,failed,accepted;
    uint64_t offered;
} PcMapSender;
typedef struct PcMapReceiver {
    PcMapDocument document;
    unsigned char seen[PC_MAP_SEEN_BYTES];
    uint64_t started,progress;
    unsigned received,ready,committed,failed,dirty,ack_base,first;
    int decision;
} PcMapReceiver;
static uint32_t pc_map_u32(const unsigned char *p)
{return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void pc_map_put32(unsigned char *p,uint32_t n)
{p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8);p[2]=(unsigned char)(n>>16);p[3]=(unsigned char)(n>>24);}
static uint32_t pc_map_crc(const void *data,size_t bytes)
{
    const unsigned char *p=(const unsigned char *)data;uint32_t crc=~0u;
    while(bytes--){crc^=*p++;for(unsigned b=0;b<8;b++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}
    return ~crc;
}
static unsigned pc_map_parts(uint32_t bytes)
{return (bytes+PC_MAP_CHUNK-1u)/PC_MAP_CHUNK;}
static int pc_map_seen(const unsigned char *bits,unsigned part)
{return !!(bits[part/8u]&(1u<<(part%8u)));}
static void pc_map_mark(unsigned char *bits,unsigned part)
{bits[part/8u]|=(unsigned char)(1u<<(part%8u));}
static void pc_map_document_clear(PcMapDocument *d)
{free(d->data);memset(d,0,sizeof *d);}
static void pc_map_receiver_clear(PcMapReceiver *r)
{pc_map_document_clear(&r->document);memset(r,0,sizeof *r);}
static int pc_map_document_set(PcMapDocument *d,const void *data,uint32_t bytes,uint32_t generation)
{
    if(!data || !bytes || bytes>PC_MAP_MAX || !generation)return 0;
    unsigned char *copy=(unsigned char *)malloc(bytes);if(!copy)return 0;
    memcpy(copy,data,bytes);pc_map_document_clear(d);d->data=copy;
    d->map_bytes=d->bytes=bytes;d->generation=generation;d->crc=pc_map_crc(copy,bytes);
    memcpy(d->title,"Custom map",11);return 1;
}
static int pc_map_document_music(PcMapDocument *d,const char *name,const void *data,unsigned bytes)
{
    if(!d->data || d->bytes!=d->map_bytes || !pc_mm_audio(name,data,bytes))return 0;
    unsigned char *p=(unsigned char *)realloc(d->data,d->map_bytes+bytes);if(!p)return 0;
    d->data=p;memcpy(p+d->map_bytes,data,bytes);d->bytes+=bytes;
    snprintf(d->music_name,sizeof d->music_name,"%s",name);pc_mm_sha256(data,bytes,d->music_sha256);return 1;
}
static unsigned pc_map_selected_bytes(const PcMapDocument *d,unsigned decision)
{return decision==2u?d->bytes:d->map_bytes;}
static void pc_map_header(unsigned char *p,const unsigned char key[8],unsigned kind,
                          const PcMapDocument *d,unsigned part,unsigned bytes)
{
    memcpy(p,"TSFMAP2",8);memcpy(p+8,key,8);pc_map_put32(p+16,kind);
    pc_map_put32(p+20,d->generation);pc_map_put32(p+24,d->bytes);
    pc_map_put32(p+28,d->crc);pc_map_put32(p+32,part);pc_map_put32(p+36,bytes);
}
static int pc_map_packet_valid(const unsigned char *p,size_t bytes,const unsigned char key[8])
{
    return p && bytes>=PC_MAP_HEADER && bytes<=PC_MAP_PACKET && !memcmp(p,"TSFMAP2",8) &&
        !memcmp(p+8,key,8) && pc_map_u32(p+20) && pc_map_u32(p+24) &&
        pc_map_u32(p+24)<=PC_MAP_WIRE_MAX && pc_map_u32(p+36)==bytes-PC_MAP_HEADER;
}
static unsigned pc_map_sender_packet(const PcMapDocument *d,PcMapSender *s,uint64_t now,
                                     const unsigned char key[8],unsigned char out[PC_MAP_PACKET])
{
    if(!d->data || s->done || s->failed)return 0;
    if(!s->accepted) {
        if(s->offered && now-s->offered<PC_MAP_RETRY)return 0;
        pc_map_header(out,key,PC_MAP_OFFER,d,0,PC_MAP_OFFER_BYTES);
        memcpy(out+PC_MAP_HEADER,d->title,32);pc_map_put32(out+PC_MAP_HEADER+32,d->map_bytes);
        memcpy(out+PC_MAP_HEADER+36,d->music_name,64);memcpy(out+PC_MAP_HEADER+100,d->music_sha256,32);
        s->offered=now;return PC_MAP_HEADER+PC_MAP_OFFER_BYTES;
    }
    if(!s->started)s->started=s->progress=now;
    if(now-s->progress>PC_MAP_TIMEOUT){s->failed=1;return 0;}
    unsigned total=pc_map_selected_bytes(d,s->accepted),count=pc_map_parts(total),first=s->first;
    /* Continue a probe until the receiver has committed, even if all chunks
     * were acknowledged and its final COMPLETE packet was lost. */
    /* ACKs describe the receiver's first incomplete64-part block. Do not
     * send beyond that block while it still has a hole: those chunks cannot
     * be acknowledged yet and repeated retries can lock onto periodic loss. */
    unsigned last=first<count?(first/PC_MAP_WINDOW+1u)*PC_MAP_WINDOW:count;
    if(last>count)last=count;if(first==count)first=count-1u;
    for(unsigned n=0;n<last-first;n++) {
        unsigned part=first+(s->cursor++%(last-first));
        if((pc_map_seen(s->seen,part) && first!=count-1u) ||
           (s->sent[part] && now-s->sent[part]<PC_MAP_RETRY))continue;
        unsigned offset=part*PC_MAP_CHUNK,bytes=total-offset;
        if(bytes>PC_MAP_CHUNK)bytes=PC_MAP_CHUNK;
        pc_map_header(out,key,PC_MAP_DATA,d,part,bytes);
        memcpy(out+PC_MAP_HEADER,d->data+offset,bytes);s->sent[part]=now;
        return PC_MAP_HEADER+bytes;
    }
    return 0;
}
static int pc_map_sender_receive(const PcMapDocument *d,PcMapSender *s,const unsigned char *p,
                                 size_t bytes,uint64_t now,const unsigned char key[8])
{
    if(!d->data || !pc_map_packet_valid(p,bytes,key) || pc_map_u32(p+20)!=d->generation ||
       pc_map_u32(p+24)!=d->bytes || pc_map_u32(p+28)!=d->crc)return 0;
    unsigned kind=pc_map_u32(p+16),base=pc_map_u32(p+32);
    if(kind==PC_MAP_ACCEPT && bytes==PC_MAP_HEADER) {
        if(!s->offered || s->failed || (base!=1u && base!=2u) || (base==2u && d->bytes==d->map_bytes))return 0;
        if(s->accepted && s->accepted!=base)return 0;
        if(!s->accepted){s->accepted=base;s->started=s->progress=now;}return 1;
    }
    if(kind!=PC_MAP_ACK && base)return 0;
    if(!s->accepted && kind!=PC_MAP_REFUSED)return 0;
    if(kind==PC_MAP_COMPLETE && bytes==PC_MAP_HEADER){s->done=1;return 1;}
    if(kind==PC_MAP_REFUSED && bytes==PC_MAP_HEADER){s->failed=1;return 1;}
    if(kind!=PC_MAP_ACK || bytes!=PC_MAP_HEADER+PC_MAP_BITS)return 0;
    unsigned count=pc_map_parts(pc_map_selected_bytes(d,s->accepted)),changed=0;
    if(base%64u || base>=count || base>s->first+PC_MAP_WINDOW)return 0;
    for(unsigned part=s->first;part<base;part++)if(!s->sent[part])return 0;
    for(unsigned bit=0;bit<64u;bit++)if(pc_map_seen(p+PC_MAP_HEADER,bit) && (base+bit>=count || !s->sent[base+bit]))return 0;
    for(unsigned bit=0;bit<64u && base+bit<count;bit++)if(pc_map_seen(p+PC_MAP_HEADER,bit) && !pc_map_seen(s->seen,base+bit)) {
        pc_map_mark(s->seen,base+bit);changed=1;
    }
    for(unsigned part=s->first;part<base;part++) {pc_map_mark(s->seen,part);changed=1;}
    while(s->first<count && pc_map_seen(s->seen,s->first))s->first++;
    if(changed)s->progress=now;
    return 1;
}
static int pc_map_receiver_receive(PcMapReceiver *r,const unsigned char *p,size_t bytes,
                                   uint64_t now,const unsigned char key[8])
{
    if(!pc_map_packet_valid(p,bytes,key))return 0;
    uint32_t generation=pc_map_u32(p+20),total=pc_map_u32(p+24),crc=pc_map_u32(p+28);
    unsigned kind=pc_map_u32(p+16);
    if(kind==PC_MAP_OFFER) {
        const char *title=(const char *)p+PC_MAP_HEADER;
        if(bytes!=PC_MAP_HEADER+PC_MAP_OFFER_BYTES || pc_map_u32(p+32) || !title[0] || !memchr(title,0,32))return 0;
        unsigned map_bytes=pc_map_u32(p+PC_MAP_HEADER+32);
        const char *music=(const char *)p+PC_MAP_HEADER+36;
        const unsigned char *sha=p+PC_MAP_HEADER+100;unsigned char zero[32]={0};
        if(!map_bytes || map_bytes>PC_MAP_MAX || map_bytes>total || total-map_bytes>PC_MAP_MUSIC_MAX ||
           !memchr(music,0,64) || (music[0] && !pc_mm_name(music)) ||
           (total>map_bytes && (!music[0] || !memcmp(sha,zero,32))) || (total==map_bytes && memcmp(sha,zero,32)))return 0;
        for(unsigned i=0;i<32u && title[i];i++)if((unsigned char)title[i]<32u || title[i]==127)return 0;
        if(r->document.generation && (int32_t)(generation-r->document.generation)<0)return 0;
        if(generation!=r->document.generation) {
            pc_map_receiver_clear(r);r->document.generation=generation;r->document.bytes=total;
            r->document.map_bytes=map_bytes;r->document.crc=crc;memcpy(r->document.title,title,32);
            memcpy(r->document.music_name,music,64);memcpy(r->document.music_sha256,sha,32);
        } else if(r->document.bytes!=total || r->document.map_bytes!=map_bytes || r->document.crc!=crc ||
                  memcmp(r->document.title,title,32) || memcmp(r->document.music_name,music,64) ||
                  memcmp(r->document.music_sha256,sha,32))return 0;
        if(r->decision)r->dirty=1;
        return 1;
    }
    /* An unsolicited body never allocates or changes the pending offer. */
    if(kind!=PC_MAP_DATA || r->decision<=0 || generation!=r->document.generation ||
       total!=r->document.bytes || crc!=r->document.crc)return 0;
    unsigned selected=pc_map_selected_bytes(&r->document,(unsigned)r->decision);
    unsigned part=pc_map_u32(p+32),length=pc_map_u32(p+36),count=pc_map_parts(selected);
    if(part>=count || length!=(part+1u<count?PC_MAP_CHUNK:selected-part*PC_MAP_CHUNK))return 0;
    if(r->document.generation && (int32_t)(generation-r->document.generation)<0)return 0;
    if(!r->document.data) {
        unsigned char *copy=(unsigned char *)calloc(selected,1);if(!copy)return 0;
        r->document.data=copy;r->started=r->progress=now;
    }
    if(r->document.bytes!=total || r->document.crc!=crc)return 0;
    if(now-r->progress>PC_MAP_TIMEOUT)r->failed=1;
    if(r->failed){r->dirty=1;return 1;}
    unsigned offset=part*PC_MAP_CHUNK;
    if(pc_map_seen(r->seen,part)) {
        if(memcmp(r->document.data+offset,p+PC_MAP_HEADER,length))r->failed=1;
    } else {
        memcpy(r->document.data+offset,p+PC_MAP_HEADER,length);pc_map_mark(r->seen,part);
        r->received++;r->progress=now;
        if(r->received==count) {
            if(pc_map_crc(r->document.data,r->document.map_bytes)!=crc)r->failed=1;
            else {
                unsigned char digest[32];
                if(r->decision==2) {
                    pc_mm_sha256(r->document.data+r->document.map_bytes,total-r->document.map_bytes,digest);
                    if(memcmp(digest,r->document.music_sha256,32) || !pc_mm_audio(r->document.music_name,
                        r->document.data+r->document.map_bytes,total-r->document.map_bytes))r->failed=1;
                }
                if(!r->failed)r->ready=1;
            }
        }
    }
    while(r->first<count && pc_map_seen(r->seen,r->first))r->first++;
    r->ack_base=((r->first<count?r->first:count-1u)/64u)*64u;r->dirty=1;return 1;
}
static unsigned pc_map_receiver_reply(PcMapReceiver *r,const unsigned char key[8],unsigned char *out)
{
    if(!r->dirty || !r->document.generation || !r->decision)return 0;
    unsigned kind=r->decision<0 || r->failed?PC_MAP_REFUSED:r->committed?PC_MAP_COMPLETE:
        !r->document.data?PC_MAP_ACCEPT:PC_MAP_ACK;
    unsigned bytes=kind==PC_MAP_ACK?PC_MAP_BITS:0u;
    pc_map_header(out,key,kind,&r->document,kind==PC_MAP_ACK?r->ack_base:kind==PC_MAP_ACCEPT?(unsigned)r->decision:0,bytes);
    if(bytes)memcpy(out+PC_MAP_HEADER,r->seen+r->ack_base/8u,bytes);
    r->dirty=0;return PC_MAP_HEADER+bytes;
}
#endif
