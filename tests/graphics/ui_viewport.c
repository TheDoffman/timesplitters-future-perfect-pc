#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pc_ui_layout.h"
#include "graphics/guest_scissor.h"
#include "graphics/native_hud.h"
#include "graphics/ui_canvas.h"
static int g_developer_hud_hidden;
static int d3d8_developer_hud_visible(void) { return 1; }
static int hud_begins;
static void native_hud_begin(void){hud_begins++;}
#define TSFP_PC_DISPLAY
#define TRUE 1
#define FALSE 0
typedef int BOOL;
typedef float FLOAT;
typedef struct {float X,Y,Width,Height,MinZ,MaxZ;} D3DVIEWPORT8;
typedef struct {float x,y,width,height,min_depth,max_depth;} RhiViewport;
typedef struct {int32_t left,top,right,bottom;} RhiRect;
enum {XBOX_D3D8_2D_AUTO,XBOX_D3D8_2D_STRETCH,XBOX_D3D8_2D_CENTRE,XBOX_D3D8_2D_LEFT,XBOX_D3D8_2D_RIGHT,XBOX_D3D8_2D_SIDE};
static struct {unsigned width,height,vertex_shader;D3DVIEWPORT8 viewport;} g_device_state;
static int g_2d_squeeze=1,g_cur_rt,g_2d_anchor=XBOX_D3D8_2D_CENTRE,g_scissor_enabled=1;
static uint32_t g_2d_tag;
static int g_2d_placement;
static unsigned g_ui_canvas_width;
/* STRETCH clears squeeze's screen-space flag after shader classification.
   Canvas scissors must consult the actual vertex path instead. */
static int g_2d_screen_space=0,g_vertex_screen_space=1;
static int d3d8_vsh_is_programmable(unsigned handle){return handle==1;}
static int d3d8_vsh_bound_pos_input(void){return g_vertex_screen_space?0:-1;}
static int d3d8_fvf_transformed(unsigned handle){return !handle && g_vertex_screen_space;}
static unsigned d3d8_GetGuestWidth(void){return 640;}
static unsigned d3d8_GetGuestHeight(void){return 480;}
static RhiRect g_scissor={20,20,620,460};
static RhiViewport actual;
typedef struct {unsigned width,height;} Mode;
static Mode pc_display_effective(void){Mode m={g_device_state.width,g_device_state.height};return m;}
static float pc_display_hud_scale(void){return 4.f*g_device_state.height/(3.f*g_device_state.width);}
static double rt_scale_x(void){return g_device_state.width/640.;}
static double rt_scale_y(void){return g_device_state.height/480.;}
static int rhi_device_ready(void){return 1;}
static void rhi_set_viewports(int n,const RhiViewport *v){actual=*v;}
static PcUiWorldAnchor g_2d_world_anchor;
/* PRODUCTION */
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL: line %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 const unsigned sizes[][2]={{640,480},{1280,1024},{1920,1080},{1920,1200},{3440,1440},{5120,1440},{7680,4320},
  {720,480},{1280,800},{2560,1080},{3840,1080},{5760,1080},{1080,1080},{1080,1920},
  {1200,1600},{1024,1280},{1001,733},{3441,1441}};
 const unsigned size_count=sizeof sizes/sizeof sizes[0];
 for(unsigned i=0;i<size_count;i++)for(int anchor=2;anchor<=4;anchor++){
  float w=sizes[i][0],h=sizes[i][1],scale=fminf(w/640,h/480);
  g_device_state.width=sizes[i][0];g_device_state.height=sizes[i][1];
  g_device_state.viewport=(D3DVIEWPORT8){0,0,640,480,0,1};g_2d_anchor=anchor;
  g_2d_squeeze=1;apply_host_viewport();RhiRect clip;CHECK(d3d8_GetScissor(&clip));
  CHECK(fabsf(actual.width/640-actual.height/480)<.001f);
  CHECK(fabsf(actual.width/640-scale)<.001f);
  CHECK(fabsf(clip.left-actual.x-20*scale)<1.1f);
  CHECK(fabsf(clip.right-actual.x-621*scale)<1.1f);
  CHECK(fabsf(clip.top-actual.y-20*scale)<1.1f);
  CHECK(fabsf(clip.bottom-actual.y-461*scale)<1.1f);
  if(anchor==3)CHECK(actual.x==0);
  if(anchor==4)CHECK(fabsf(actual.x+actual.width-w)<.001f);
  g_2d_squeeze=0;apply_host_viewport();CHECK(actual.x==0 && actual.y==0 && actual.width==w && actual.height==h);
 }
 /* Captured crane clip: 639/479 must cover the full physical right/bottom.
    Unrelated tags and partial clips must keep their original bounds. */
 g_2d_squeeze=0;g_2d_placement=1;g_2d_tag=0x137010;
 for(unsigned i=0;i<size_count;i++)for(unsigned inclusive=0;inclusive<2;inclusive++){
  g_device_state.width=sizes[i][0];g_device_state.height=sizes[i][1];
  g_scissor=(RhiRect){0,0,inclusive?639:640,inclusive?479:480};
  RhiRect stored=g_scissor,clip;CHECK(d3d8_GetScissor(&clip));
  CHECK(clip.left==0 && clip.top==0 && clip.right==sizes[i][0] && clip.bottom==sizes[i][1]);
  CHECK(!memcmp(&stored,&g_scissor,sizeof stored));
  g_2d_tag=0;d3d8_GetScissor(&clip);
  CHECK(clip.right==(int)ceil((stored.right+1.)*rt_scale_x()));
  CHECK(clip.bottom==(int)ceil((stored.bottom+1.)*rt_scale_y()));g_2d_tag=0x137010;
  g_scissor.left=1;d3d8_GetScissor(&clip);
  CHECK(clip.right==(int)ceil((stored.right+1.)*rt_scale_x()));
 }
 /* The marker centre stays at its world-projected pixel while both axes
    use the same pixel scale. Labels retain the outline anchor. */
 for(unsigned i=0;i<size_count;i++)for(int position=0;position<=10;position++)
 for(unsigned half_width=4;half_width<=64;half_width*=4) {
  float centre=64.f*position,vertices[]={centre-half_width,centre+half_width};
  float label[]={centre+15,centre+22};
  xbox_D3D8SetTwoDPlacement(2,0x142d10);
  CHECK(pc_ui_world_draw(&g_2d_world_anchor,vertices,4,2,0,640));
  float saved=g_2d_world_anchor.x;
  CHECK(!pc_ui_world_draw(&g_2d_world_anchor,label,4,2,0,640));
  CHECK(g_2d_world_anchor.x==saved);
  g_device_state.width=sizes[i][0];g_device_state.height=sizes[i][1];
  g_device_state.viewport=(D3DVIEWPORT8){0,0,640,480,0,1};
  g_2d_anchor=2;g_2d_squeeze=1;apply_host_viewport();
  CHECK(fabsf(actual.x+centre*actual.width/640-centre*sizes[i][0]/640)<.002f);
  CHECK(fabsf(actual.width/640-actual.height/480)<.001f);
  /* Another objective in the same frame must acquire its own anchor. */
  float next[]={640-centre-12,640-centre+12};
  xbox_D3D8SetTwoDPlacement(2,0x142d10);
  CHECK(!g_2d_world_anchor.ready);
  CHECK(pc_ui_world_draw(&g_2d_world_anchor,next,4,2,0,640));
  apply_host_viewport();
  CHECK(fabsf(actual.x+(640-centre)*actual.width/640-
              (640-centre)*sizes[i][0]/640)<.002f);
  xbox_D3D8SetTwoDPlacement(2,0);
  CHECK(!g_2d_world_anchor.active && !g_2d_world_anchor.ready);
  CHECK(!pc_ui_world_draw(&g_2d_world_anchor,vertices,4,2,0,640));
 }
 pc_ui_world_begin(&g_2d_world_anchor,2,0x142d10);
 float invalid[]={NAN,10};
 CHECK(!pc_ui_world_draw(&g_2d_world_anchor,invalid,4,2,0,640));
 CHECK(!g_2d_world_anchor.ready);
 /* Named skulls: execute the real viewport and scissor, then compare the
    rendered name bounds with both CPU-fitted half sprites in output pixels.
    Include names away from both screen centres and tall output. */
 for(unsigned i=0;i<size_count;i++)for(unsigned pos=0;pos<3;pos++)
 for(unsigned name_width=8;name_width<=128;name_width*=4) {
  float cx=pos==0?80.f:pos==1?320.f:560.f,cy=pos==0?70.f:pos==1?240.f:410.f;
  float left=cx-name_width*.5f,right=cx+name_width*.5f;
  float label[]={left,cy-10,right,cy-10,left,cy+10,right,cy+10};
  g_device_state.width=sizes[i][0];g_device_state.height=sizes[i][1];
  g_device_state.viewport=(D3DVIEWPORT8){0,0,640,480,0,1};
  xbox_D3D8SetTwoDPlacement(2,0x13ce13);
  CHECK(pc_ui_world_draw(&g_2d_world_anchor,label,8,4,0,640));
  CHECK(g_2d_world_anchor.vertical);
  g_2d_squeeze=1;apply_host_viewport();
  CHECK(fabsf(actual.x+cx*actual.width/640-cx*sizes[i][0]/640)<.002f);
  CHECK(fabsf(actual.y+cy*actual.height/480-cy*sizes[i][1]/480)<.002f);
  CHECK(fabsf(actual.width/640-actual.height/480)<.001f);
  for(unsigned half=0;half<2;half++) {
   float edge=half?right:left,xy[]={edge+(half?12:-12),cy-18,edge,cy+18};
   pc_ui_actor_icon_shape(xy,pc_display_hud_scale(),(float)name_width,half);
   CHECK(fabsf(xy[2]*sizes[i][0]/640-(actual.x+edge*actual.width/640))<.002f);
   CHECK(fabsf((xy[1]+xy[3])*.5f*sizes[i][1]/480-(actual.y+cy*actual.height/480))<.002f);
  }
  g_scissor=(RhiRect){(int)left,(int)(cy-10),(int)right-1,(int)(cy+10)-1};
  RhiRect clip;CHECK(d3d8_GetScissor(&clip));
  CHECK(fabsf(clip.left-(actual.x+left*actual.width/640))<1.1f);
  CHECK(fabsf(clip.top-(actual.y+(cy-10)*actual.height/480))<1.1f);
  float next[]={600-cx,480-cy,620-cx,490-cy};
  CHECK(!pc_ui_world_draw(&g_2d_world_anchor,next,8,2,0,640));
  CHECK(fabsf(g_2d_world_anchor.x-cx/640)<.0001f);
 }
 {
  int placement=g_2d_placement,anchor=g_2d_anchor;uint32_t tag=g_2d_tag;
  xbox_D3D8SetTwoDPlacement(TSFP_NATIVE_HUD_BEGIN,TSFP_NATIVE_HUD_TAG);
  xbox_D3D8SetTwoDPlacement(TSFP_NATIVE_HUD_END,TSFP_NATIVE_HUD_TAG);
  CHECK(hud_begins==1 && g_2d_placement==placement && g_2d_anchor==anchor && g_2d_tag==tag);
 }
 /* Expanded screen pixels normalize before clipping; the full viewport is
    retained. Partial viewports/offscreen targets must keep their own scale. */
 g_device_state.width=3440;g_device_state.height=1440;
 g_device_state.viewport=(D3DVIEWPORT8){0,0,640,480,0,1};
 g_2d_squeeze=0;g_scissor=(RhiRect){0,0,1146,479};
 xbox_D3D8SetTwoDPlacement(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG|1147);
 CHECK(d3d8_GetUiCanvasWidth()==1147);apply_host_viewport();
 CHECK(actual.width==3440 && actual.height==1440);
 RhiRect canvas_clip;CHECK(d3d8_GetScissor(&canvas_clip));
 CHECK(canvas_clip.left==0 && canvas_clip.right==3440 && canvas_clip.bottom==1440);
 g_device_state.vertex_shader=1;CHECK(d3d8_GetScissor(&canvas_clip));CHECK(canvas_clip.right==3440);
 g_vertex_screen_space=0;CHECK(d3d8_GetScissor(&canvas_clip));CHECK(canvas_clip.right>3440);
 g_vertex_screen_space=1;
 g_cur_rt=1;CHECK(d3d8_GetUiCanvasWidth()==640);g_cur_rt=0;
 g_device_state.viewport.Width=320;CHECK(d3d8_GetUiCanvasWidth()==640);
 xbox_D3D8SetTwoDPlacement(TSFP_UI_CANVAS_HINT,TSFP_UI_CANVAS_TAG);
 CHECK(g_ui_canvas_width==0);
 puts("PASS: production viewport/scissor and named skulls at 18 ratios");return 0;
}
