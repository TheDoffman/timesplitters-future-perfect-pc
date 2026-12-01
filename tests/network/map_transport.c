/* Two real processes, each using the production shared desktop transport. */
#include "pc_network_platform.h"
#include "pc_network.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static unsigned char memory[4096],received[0x80000];
static uint32_t args[8];
static unsigned expected_bytes,installs;
static unsigned char audio[128*1024];
static unsigned choice;
static uint32_t addr(unsigned offset){return 0x10000u+offset;}
static uint32_t call(uint32_t fn){return pc_network_call(fn,args,(ptrdiff_t)(uintptr_t)memory-0x10000);}
static void pause_ms(unsigned ms){
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms*1000u);
#endif
}
static unsigned char pattern(unsigned i,unsigned round)
{return (unsigned char)(i*37u+(i>>8)+round*17u);}
static int install(const void *data,unsigned bytes,void *ctx)
{
    (void)ctx;
    if(bytes!=expected_bytes || installs>=2)return 0;
    const unsigned char *p=(const unsigned char *)data;
    for(unsigned i=0;i<bytes;i++)if(p[i]!=pattern(i,installs))return 0;
    memcpy(received,data,bytes);installs++;return 1;
}
int main(int argc,char **argv)
{
    CHECK(argc==8);choice=(unsigned)strtoul(argv[7],NULL,10);CHECK(choice<=2);
    memset(audio,123,sizeof audio);memcpy(audio,"RIFF",4);memcpy(audio+8,"WAVE",4);int host=!strcmp(argv[1],"host"),online=!strcmp(argv[2],"online");
    unsigned port=(unsigned)strtoul(argv[3],NULL,10),bridge=(unsigned)strtoul(argv[4],NULL,10);
    expected_bytes=(unsigned)strtoul(argv[6],NULL,10);CHECK(expected_bytes && expected_bytes<=sizeof received);
    const char *self=online?(host?"10.254.0.1":"10.254.0.2"):(host?"127.0.0.2":"127.0.0.3");
    const char *remote=online?(host?"10.254.0.2":"10.254.0.1"):(host?"127.0.0.3":"127.0.0.2");
#ifdef _WIN32
    _putenv_s("TSFP_NETWORK","1");_putenv_s("TSFP_NET_BIND",online?"":self);
#else
    setenv("TSFP_NETWORK","1",1);setenv("TSFP_NET_BIND",online?"":self,1);
#endif
    if(online){char config[128];snprintf(config,sizeof config,"%u %s %s",bridge,
        host?"00112233445566778899aabbccddeeff":"112233445566778899aabbccddeeff00",self);CHECK(pc_network_set_online(config));}
    args[0]=2;args[1]=2;args[2]=254;uint32_t socket_id=call(0x4317b1);CHECK(socket_id!=UINT32_MAX);
    NetGuestAddress local={2,htons((uint16_t)port),0,{0}};memcpy(memory,&local,sizeof local);
    args[0]=socket_id;args[1]=addr(0);args[2]=16;CHECK(!call(0x431802));
    args[0]=addr(150);args[1]=addr(160);CHECK(!call(0x43170b));CHECK(!call(0x431716));
    unsigned char key[8];
    if(host){FILE *f=fopen(argv[5],"wb");CHECK(f);CHECK(fwrite(memory+150,1,8,f)==8);fclose(f);memcpy(key,memory+150,8);}
    else {FILE *f=fopen(argv[5],"rb");CHECK(f);CHECK(fread(key,1,8,f)==8);fclose(f);}
    uint32_t remote_ip;CHECK(net_inet_pton(AF_INET,remote,&remote_ip)==1);
    memset(memory+500,0,36);memcpy(memory+500,&remote_ip,4);memcpy(memory+550,key,8);
    if(!host) {args[0]=addr(500);args[1]=addr(550);args[2]=addr(600);CHECK(!call(0x43172c));}
    pc_network_map_context(host?1u:2u,host?0:remote_ip);
    unsigned char *source=(unsigned char *)malloc(expected_bytes);CHECK(source);
    for(unsigned i=0;i<expected_bytes;i++)source[i]=pattern(i,0);
    uint32_t generation=host?pc_network_map_offer_music(remote_ip,source,expected_bytes,"host.wav",choice?audio:NULL,choice?sizeof audio:0):0;
    if(host)CHECK(generation);
    unsigned approvals=0;uint64_t asked=0;
    unsigned rounds=0;uint64_t started=net_milliseconds(),completed=0;
    /* Two revisions may each use the production 30-second inactivity budget,
     * plus the explicit consent delays. Windows Sleep(2) can tick at 15.6ms. */
    while(net_milliseconds()-started<65000u) {
        args[0]=socket_id;args[1]=addr(1000);args[2]=1;args[3]=0;args[4]=0;args[5]=0;
        CHECK(call(0x431866)==UINT32_MAX); /* extensions are consumed before Xbox's one-byte receive limit */
        if(!host) {
            PcNetworkMapOffer offer;
            if(pc_network_map_pending(&offer)) {
                CHECK(!pc_network_map_prefix_allowed(received,expected_bytes));
                if(!asked)asked=net_milliseconds();
                CHECK(installs==approvals); /* no body install while waiting */
                if(net_milliseconds()-asked>=750u) {
                    PcNetworkMapOffer stale=offer;stale.crc^=1u;CHECK(!pc_network_map_decide(&stale,1));
                    CHECK(offer.map_bytes==expected_bytes && offer.music_bytes==(choice?sizeof audio:0));
                    CHECK(pc_network_map_decide(&offer,choice?choice:1));CHECK(!pc_network_map_decide(&offer,1));
                    approvals++;asked=0;
                }
            }
            unsigned before=installs;PcNetworkMapOffer prepared;void *song=NULL;unsigned song_bytes=0;
            if(pc_network_map_prepare(&prepared,&song,&song_bytes)) {
                CHECK(song_bytes==(choice==2?sizeof audio:0));
                if(song_bytes)CHECK(song && !memcmp(song,audio,sizeof audio));else CHECK(!song);
                PcNetworkMapOffer stale=prepared;stale.epoch++;CHECK(!pc_network_map_install_for(&stale,install,NULL));
                CHECK(pc_network_map_install_for(&prepared,install,NULL)==1);free(song);
            }
            if(installs>before) {
                CHECK(pc_network_map_prefix_allowed(received,expected_bytes));
                received[0]^=1u;CHECK(!pc_network_map_prefix_allowed(received,expected_bytes));received[0]^=1u;
            }
        }
        pc_network_map_tick();
        if(host) {
            int ready=pc_network_map_ready(remote_ip,generation);
            if(ready<0) {
                PcNetworkMapProgress progress=pc_network_map_progress();
                fprintf(stderr,"transfer failed: generation %u, rounds %u, progress %u%%, failed %u\n",
                        generation,rounds,progress.percent,progress.failed);
            }
            CHECK(ready>=0);
            if(ready) {
                CHECK(pc_network_map_matches(remote_ip,generation,source,expected_bytes));
                pc_network_map_release(remote_ip,generation);rounds++;
                if(rounds==2)break;
                for(unsigned i=0;i<expected_bytes;i++)source[i]=pattern(i,rounds);
                generation=pc_network_map_offer_music(remote_ip,source,expected_bytes,"host.wav",choice?audio:NULL,choice?sizeof audio:0);CHECK(generation);
            }
        } else if(installs==2) {
            if(!completed)completed=net_milliseconds();
            if(net_milliseconds()-completed>=1000u)break;
        }
        pause_ms(2);
    }
    if(!(host?rounds==2:installs==2)) {
        PcNetworkMapProgress progress=pc_network_map_progress();
        fprintf(stderr,"transfer deadline: %s, rounds %u, installs %u, approvals %u, progress %u%%, failed %u\n",
                host?"host":"guest",rounds,installs,approvals,progress.percent,progress.failed);
    }
    CHECK(host?rounds==2:installs==2);
    if(!host)for(unsigned i=0;i<expected_bytes;i++)CHECK(received[i]==pattern(i,1));
    pc_network_map_context(0,0);pc_network_shutdown();free(source);
    printf("PASS: %s %s map transfer, %u bytes, two revisions\n",host?"host":"guest",online?"Online bridge":"LAN",expected_bytes);return 0;
}
