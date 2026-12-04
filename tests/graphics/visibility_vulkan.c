/* Compile the production Vulkan query adapter against asynchronous API replies. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef int VkResult;
typedef uint64_t VkQueryPool;
typedef struct RhiOcclusion RhiOcclusion;
typedef struct { int sType; int queryType; uint32_t queryCount; } VkQueryPoolCreateInfo;
enum { VK_SUCCESS=0, VK_NOT_READY=1, VK_ERROR_DEVICE_LOST=-4,
       VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO=1, VK_QUERY_TYPE_OCCLUSION=2,
       VK_QUERY_RESULT_64_BIT=4, VK_QUERY_CONTROL_PRECISE_BIT=8, T_QUERY=9 };
static struct { int dev,feat_occlusion_precise,timeline; uint64_t completed,submitted; } V;
static uint64_t gpu_complete,values[64];
static VkResult query_reply,semaphore_reply;
static unsigned destroyed,retired;
static int vkCreateQueryPool(int dev,const VkQueryPoolCreateInfo *info,void *allocator,VkQueryPool *pool){
    (void)allocator;assert(dev==1 && info->queryType==VK_QUERY_TYPE_OCCLUSION && info->queryCount==64);*pool=17;return VK_SUCCESS;
}
static void vkDestroyQueryPool(int dev,VkQueryPool pool,void *allocator){(void)allocator;assert(dev==1 && pool==17);destroyed++;}
static int vkGetSemaphoreCounterValue(int dev,int timeline,uint64_t *complete){assert(dev==1 && timeline==1);*complete=gpu_complete;return semaphore_reply;}
static int vkGetQueryPoolResults(int dev,VkQueryPool pool,uint32_t first,uint32_t count,size_t bytes,void *data,size_t stride,unsigned flags){
    assert(dev==1 && pool==17 && first==0 && bytes==count*sizeof(uint64_t) && stride==sizeof(uint64_t));
    assert(flags==VK_QUERY_RESULT_64_BIT); /* The normal polling API must not wait. */
    if(query_reply==VK_SUCCESS)memcpy(data,values,bytes);
    else ((uint64_t *)data)[0]=UINT64_MAX; /* Unavailable/partial output must never escape. */
    return query_reply;
}
static void trash(int kind,uint64_t pool,void *allocation){(void)allocation;assert(kind==T_QUERY && pool==17);retired++;}
static void end_rendering(void){}
static int cmd(void){return 1;}
static void vkCmdResetQueryPool(int command,VkQueryPool pool,uint32_t first,uint32_t count){assert(command==1 && pool==17 && first==0 && count==64);}
static void vkCmdBeginQuery(int command,VkQueryPool pool,uint32_t index,unsigned flags){assert(command==1 && pool==17 && index<64 && flags==VK_QUERY_CONTROL_PRECISE_BIT);}
static void vkCmdEndQuery(int command,VkQueryPool pool,uint32_t index){assert(command==1 && pool==17 && index<64);}
#include "graphics/rhi_visibility_vulkan.inc"
int main(void){
    V.dev=V.feat_occlusion_precise=V.timeline=1;
    RhiOcclusion *q=v_occlusion_create();assert(q);
    uint64_t output=1234;
    assert(v_occlusion_result(q,&output)==-1 && output==1234);
    assert(v_occlusion_begin(q));assert(v_visibility_draw_begin());v_visibility_draw_end(1);assert(v_occlusion_end(q));
    assert(v_occlusion_result(q,&output)==0 && output==1234); /* Submitted work is pending. */
    gpu_complete=1;query_reply=VK_NOT_READY;
    assert(v_occlusion_result(q,&output)==0 && output==1234); /* Timeline ready, host result pending. */
    query_reply=VK_ERROR_DEVICE_LOST;
    assert(v_occlusion_result(q,&output)==-1 && output==1234);
    query_reply=VK_SUCCESS;values[0]=4096;
    assert(v_occlusion_result(q,&output)==1 && output==4096);
    V.submitted=1;assert(v_occlusion_begin(q));
    assert(v_visibility_draw_begin());v_visibility_draw_end(1);
    assert(v_visibility_draw_begin());v_visibility_draw_end(1);assert(v_occlusion_end(q));
    gpu_complete=2;values[0]=2048;values[1]=4096;
    assert(v_occlusion_result(q,&output)==1 && output==6144);
    values[0]=UINT64_MAX;values[1]=1;output=1234;
    assert(v_occlusion_result(q,&output)==-1 && output==1234);
    semaphore_reply=VK_ERROR_DEVICE_LOST;
    assert(v_occlusion_result(q,&output)==-1 && output==1234);
    semaphore_reply=VK_SUCCESS;v_occlusion_destroy(q);assert(destroyed==1 && retired==0);
    puts("PASS: Vulkan query readiness, errors, sums, reuse and output preservation");
    return 0;
}
