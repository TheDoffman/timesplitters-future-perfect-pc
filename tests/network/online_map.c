#include <assert.h>
#include <stdio.h>
#include "network/pc_online_map.h"
static unsigned char memory[0x80000];
static unsigned reads;
static int read_guest(void *ctx,uint32_t address,void *out,size_t bytes)
{
    (void)ctx;reads++;
    if(address<0x1000 || address-0x1000>sizeof memory || bytes>sizeof memory-(address-0x1000))return 0;
    memcpy(out,memory+address-0x1000,bytes);return 1;
}
static void word(unsigned offset,uint32_t value)
{for(unsigned i=0;i<4;i++)memory[offset+i]=(unsigned char)(value>>(i*8));}
static void prepare(void)
{
    memset(memory,0,sizeof memory);word(0,0xc77667);word(4,0x12d);
    word(8,0xc77668);word(12,0x3dc);reads=0;
}
int main(void)
{
    char title[64];prepare();strcpy((char *)memory+16+0x62,"My arena");
    assert(pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title) && !strcmp(title,"My arena") && reads==3);
    strcpy((char *)memory+16+0x62,"Caf\xe9 arena");
    assert(pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title) && !strcmp(title,"Caf\xe9 arena"));
    strcpy((char *)memory+16+0x62,"Bad\nname   ");
    assert(pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title) && !strcmp(title,"Bad?name"));
    assert(pc_online_map_name(NULL,read_guest,0x1000,title,4) && !strcmp(title,"Bad"));
    assert(!pc_online_map_name(NULL,read_guest,0x1000,title,1) && !title[0]);
    memset(memory+16+0x62,'X',32);assert(!pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title));
    prepare();word(12,UINT32_MAX);assert(!pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title));
    reads=0;assert(!pc_online_map_name(NULL,read_guest,UINT32_MAX-4,title,sizeof title) && !reads);
    prepare();word(8,0xc7766a);assert(!pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title));
    prepare();word(0,0);assert(!pc_online_map_name(NULL,read_guest,0x1000,title,sizeof title));
    puts("PASS: bounded custom map titles, native character set, control filtering, truncation, malformed input and overflow rejection");return 0;
}
