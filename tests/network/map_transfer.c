#include <assert.h>
#include <stdio.h>
#include "network/pc_map_transfer.h"
static const unsigned char key[8]={1,2,3,4,5,6,7,8};
static void roundtrip(unsigned bytes,unsigned music_bytes,unsigned decision,int corrupt)
{
    unsigned char *data=(unsigned char *)malloc(bytes),packet[PC_MAP_PACKET],reply[PC_MAP_HEADER+PC_MAP_BITS];
    assert(data);for(unsigned i=0;i<bytes;i++)data[i]=(unsigned char)(i*37u+(i>>8));
    PcMapDocument d={0};PcMapSender s={0};PcMapReceiver r={0};
    assert(pc_map_document_set(&d,data,bytes,7));
    unsigned char *music=NULL;
    if(music_bytes) {
        music=(unsigned char *)malloc(music_bytes);assert(music);memset(music,123,music_bytes);
        memcpy(music,"RIFF",4);memcpy(music+8,"WAVE",4);
        assert(pc_map_document_music(&d,"song.wav",music,music_bytes));
        if(corrupt)d.data[bytes+music_bytes-1]^=1;
    }
    unsigned seq=0,acks=0,complete_lost=0;
    for(uint64_t now=100;now<1200000 && !s.done && !s.failed;now+=16) {
        unsigned char queue[32][PC_MAP_PACKET];unsigned sizes[32],count=0;
        for(unsigned i=0;i<32;i++) {
            unsigned n=pc_map_sender_packet(&d,&s,now,key,packet);if(!n)break;
            if(++seq%5==0)continue; /* bounded packet loss */
            memcpy(queue[count],packet,n);sizes[count++]=n;
        }
        while(count) { /* reverse each batch; duplicate some parts */
            unsigned i=--count;
            assert(pc_map_receiver_receive(&r,queue[i],sizes[i],now,key));
            if(i%3==0)assert(pc_map_receiver_receive(&r,queue[i],sizes[i],now,key));
        }
        if(r.document.generation && !r.decision) {
            assert(!r.document.data && !r.received);r.decision=(int)decision;r.dirty=1;
        }
        if(r.ready && !r.committed) {
            assert(r.document.map_bytes==bytes && !memcmp(r.document.data,data,bytes));
            if(decision==2)assert(!memcmp(r.document.data+bytes,music,music_bytes));
            r.committed=1;r.dirty=1;
        }
        unsigned n=pc_map_receiver_reply(&r,key,reply);
        if(n && pc_map_u32(reply+16)==PC_MAP_COMPLETE && !complete_lost)complete_lost=1;
        else if(n && ++acks%3)assert(pc_map_sender_receive(&d,&s,reply,n,now,key));
    }
    if(corrupt)assert(s.failed && r.failed && !r.ready && !r.committed);
    else {if(!s.done)fprintf(stderr,"transfer map=%u music=%u decision=%u first=%u received=%u failed=%u/%u ready=%u\n",bytes,music_bytes,decision,s.first,r.received,s.failed,r.failed,r.ready);assert(s.done && !s.failed && r.committed && complete_lost);}
    assert(!memcmp(r.document.data,data,bytes));
    pc_map_receiver_clear(&r);pc_map_document_clear(&d);free(data);free(music);
}
/* Reproduce the Online trace: hole213, received but unacknowledged chunks
 *256..276, and every11th DATA packet dropped. A window crossing the64-part
 * ACK block repeatedly retransmits22 packets, losing213 on every retry. */
static void periodic_loss_boundary(void)
{
    unsigned bytes=512u*PC_MAP_CHUNK;
    unsigned char *data=(unsigned char *)calloc(bytes,1),packet[PC_MAP_PACKET],reply[PC_MAP_HEADER+PC_MAP_BITS];
    PcMapDocument d={0};PcMapSender s={0};PcMapReceiver r={0};
    assert(data && pc_map_document_set(&d,data,bytes,99));
    unsigned n=pc_map_sender_packet(&d,&s,100,key,packet);
    assert(pc_map_receiver_receive(&r,packet,n,100,key));
    r.decision=1;r.dirty=1;n=pc_map_receiver_reply(&r,key,reply);
    assert(pc_map_sender_receive(&d,&s,reply,n,100,key));
    for(unsigned part=0;part<=276;part++) {
        s.sent[part]=100;
        if(part==213 || part==266)continue;
        pc_map_header(packet,key,PC_MAP_DATA,&d,part,PC_MAP_CHUNK);
        memcpy(packet+PC_MAP_HEADER,data+part*PC_MAP_CHUNK,PC_MAP_CHUNK);
        assert(pc_map_receiver_receive(&r,packet,PC_MAP_PACKET,100,key));
        if(part<256)pc_map_mark(s.seen,part);
    }
    s.first=213;s.cursor=0;unsigned sequence=10;
    for(uint64_t now=300;now<12000 && !s.done;now+=PC_MAP_RETRY) {
        for(unsigned i=0;i<64;i++) {
            n=pc_map_sender_packet(&d,&s,now,key,packet);if(!n)break;
            if(++sequence%11u)assert(pc_map_receiver_receive(&r,packet,n,now,key));
        }
        if(r.ready){r.committed=1;r.dirty=1;}
        n=pc_map_receiver_reply(&r,key,reply);
        if(n)assert(pc_map_sender_receive(&d,&s,reply,n,now,key));
    }
    assert(s.done && r.committed && !s.failed && !r.failed);
    pc_map_receiver_clear(&r);pc_map_document_clear(&d);free(data);
}
static void rejects(void)
{
    unsigned char data[1100]={0},packet[PC_MAP_PACKET],reply[PC_MAP_HEADER+PC_MAP_BITS];
    PcMapDocument d={0};PcMapReceiver r={0};PcMapSender s={0};
    assert(!pc_map_document_set(&d,data,0,1));assert(!pc_map_document_set(&d,data,PC_MAP_MAX+1,1));
    assert(!pc_map_document_set(&d,data,sizeof data,0));assert(pc_map_document_set(&d,data,sizeof data,2));
    unsigned n=pc_map_sender_packet(&d,&s,100,key,packet);assert(n && pc_map_u32(packet+16)==PC_MAP_OFFER);
    unsigned char other[8]={9};assert(!pc_map_receiver_receive(&r,packet,n,100,other));
    assert(!pc_map_receiver_receive(&r,packet,n-1,100,key));
    pc_map_put32(packet+24,PC_MAP_MAX+1);assert(!pc_map_receiver_receive(&r,packet,n,100,key));
    pc_map_put32(packet+24,sizeof data);pc_map_put32(packet+32,1);
    assert(!pc_map_receiver_receive(&r,packet,n,100,key));pc_map_put32(packet+32,0);
    assert(pc_map_receiver_receive(&r,packet,n,100,key));assert(!r.document.data && !r.decision);
    assert(!pc_map_receiver_reply(&r,key,reply));
    /* Body cannot allocate or install before explicit consent. */
    pc_map_header(packet,key,PC_MAP_DATA,&d,0,PC_MAP_CHUNK);memcpy(packet+PC_MAP_HEADER,data,PC_MAP_CHUNK);
    assert(!pc_map_receiver_receive(&r,packet,PC_MAP_HEADER+PC_MAP_CHUNK,101,key));assert(!r.document.data);
    assert(!pc_map_sender_packet(&d,&s,101,key,packet));
    r.decision=-1;r.dirty=1;n=pc_map_receiver_reply(&r,key,reply);
    assert(pc_map_sender_receive(&d,&s,reply,n,101,key) && s.failed);
    pc_map_receiver_clear(&r);memset(&s,0,sizeof s);
    n=pc_map_sender_packet(&d,&s,200,key,packet);assert(pc_map_receiver_receive(&r,packet,n,200,key));
    r.decision=1;r.dirty=1;n=pc_map_receiver_reply(&r,key,reply);
    assert(pc_map_sender_receive(&d,&s,reply,n,200,key) && s.accepted);
    n=pc_map_sender_packet(&d,&s,201,key,packet);assert(pc_map_receiver_receive(&r,packet,n,201,key));
    packet[PC_MAP_HEADER]^=1;assert(pc_map_receiver_receive(&r,packet,n,202,key) && r.failed);
    pc_map_receiver_clear(&r);memset(&s,0,sizeof s);
    n=pc_map_sender_packet(&d,&s,300,key,packet);assert(pc_map_receiver_receive(&r,packet,n,300,key));
    r.decision=1;r.dirty=1;n=pc_map_receiver_reply(&r,key,reply);assert(pc_map_sender_receive(&d,&s,reply,n,300,key));
    n=pc_map_sender_packet(&d,&s,301,key,packet);assert(pc_map_receiver_receive(&r,packet,n,301,key));
    pc_map_put32(packet+20,1);assert(!pc_map_receiver_receive(&r,packet,n,302,key));
    pc_map_put32(packet+20,2);assert(pc_map_receiver_receive(&r,packet,n,30302,key) && r.failed);
    /* New generation, same bytes, still needs a new decision. */
    d.generation=3;memset(&s,0,sizeof s);n=pc_map_sender_packet(&d,&s,30400,key,packet);
    assert(pc_map_receiver_receive(&r,packet,n,30400,key));assert(!r.decision && !r.document.data && !r.committed);
    pc_map_receiver_clear(&r);pc_map_document_clear(&d);
}
int main(void)
{
    const unsigned sizes[]={0x8000,0x8001,0x10000,0x20000,0x40000,PC_MAP_MAX};
    for(unsigned i=0;i<sizeof sizes/sizeof sizes[0];i++)roundtrip(sizes[i],0,1,0);
    roundtrip(0x7ffe0,1048576,1,0); /* no audio chunks when declined */
    roundtrip(0x7ffe0,1048576,2,0);
    roundtrip(0x7ffe0,1048576,2,1);
    roundtrip(0x7ffe0,PC_MAP_MUSIC_MAX,2,0);
    {unsigned n=0u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={227,176,196,66,152,252,28,20,154,251,244,200,153,111,185,36,39,174,65,228,100,155,147,76,164,149,153,27,120,82,184,85};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=1u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={202,151,129,18,202,27,189,202,250,194,49,179,154,35,220,77,167,134,239,248,20,124,78,114,185,128,119,133,175,238,72,187};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=55u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={159,67,144,248,211,12,45,217,46,201,240,149,182,94,43,154,233,176,169,37,165,37,142,36,28,159,30,145,15,115,67,24};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=56u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={179,84,57,164,172,111,9,72,182,214,249,227,198,175,15,95,89,12,226,15,27,222,112,144,239,121,112,104,110,198,115,138};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=63u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={125,62,116,160,93,125,177,91,206,74,217,236,6,88,234,152,227,240,110,238,207,22,180,198,255,242,218,69,125,220,47,52};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=64u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={255,224,84,254,122,224,203,109,198,92,58,249,182,29,82,9,244,57,133,29,180,61,11,165,153,115,55,223,21,70,104,235};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=65u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={99,83,97,196,139,185,234,177,65,152,231,110,168,171,127,26,65,104,93,106,214,42,169,20,109,48,29,79,23,235,10,224};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {unsigned n=1000000u;unsigned char *p=(unsigned char *)malloc(n?n:1),hash[32];const unsigned char expected[32]={205,199,110,92,153,20,251,146,129,161,199,226,132,215,62,103,241,128,154,72,164,151,32,14,4,109,57,204,199,17,44,208};memset(p,97,n);pc_mm_sha256(p,n,hash);assert(!memcmp(hash,expected,32));free(p);}
    {
        unsigned char map[116]={0};char name[64];pc_map_put32(map,0xc77667);pc_map_put32(map+4,0x12d);
        pc_map_put32(map+8,0xc77668);pc_map_put32(map+12,16);map[30]=map[31]=255;
        pc_map_put32(map+32,0xc776f7);pc_map_put32(map+36,0x44);map[40]=1;map[42]=8;memcpy(map+44,"song.wav",9);
        assert(pc_mm_map_name(map,sizeof map,name) && !strcmp(name,"song.wav"));
        map[30]=map[31]=0;assert(!pc_mm_map_name(map,sizeof map,name) && !name[0]);
        assert(!pc_mm_name("../song.wav") && !pc_mm_name("C:song.wav"));
    }
    periodic_loss_boundary();rejects();puts("PASS: complete map transfers through 512KB, loss/reorder/duplicates, lost final ACK, bounds/key/CRC/stale/timeout rejection");return 0;
}
