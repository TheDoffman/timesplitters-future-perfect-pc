/* Aspect-sized native icons; original artwork and fallback runs are compiled. */
#include "pc_input_icon_layout.h"
#ifndef TSFP_INPUT_ICON_SIZE
#define TSFP_INPUT_ICON_SIZE 32
#endif
/* Only binding value cells opt in; captions and footer text retain their scale. */
static RECOMP_TLS float input_icon_cell_height,input_icon_cell_width;
#ifndef TSFP_KEYCAP_TEST
extern int tsfp_input_icon_begin(const void *spans,unsigned count,unsigned size,unsigned pixels);
extern void tsfp_input_icon_end(void);
#endif
static int input_icon_id(int key)
{
    return key>=0 && key<256?input_icon_lookup[key]:-1;
}
/* Cache the composited image, so its edge is filtered together with the art
 * by the same textured-quad path. Separate rectangles produce jagged seams. */
static const PcInputIconSpan *input_icon_edged(PcInputIconImage image,unsigned *count)
{
    if(!image.count)return NULL;
    typedef struct {unsigned first,count;PcInputIconSpan *spans;} EdgeImage;
    enum { CACHE_COUNT=sizeof(input_icons)/sizeof(input_icons[0]) };
    static EdgeImage cache[CACHE_COUNT];
    for(unsigned i=0;i<CACHE_COUNT;i++)if(cache[i].spans && cache[i].first==image.first) {
        *count=cache[i].count;return cache[i].spans;
    }
    unsigned slot=0;while(slot<CACHE_COUNT && cache[slot].spans)slot++;
    if(slot==CACHE_COUNT)return NULL;
    unsigned size=TSFP_INPUT_ICON_SIZE;
    unsigned char *rgba=calloc(size*size,4),*alpha=calloc(size*size,1);
    PcInputIconSpan *spans=malloc(size*size*sizeof *spans);
    if(!rgba || !alpha || !spans){free(rgba);free(alpha);free(spans);return NULL;}
    for(unsigned i=0;i<image.count;i++) {
        const PcInputIconSpan *s=&input_icon_spans[image.first+i];
        for(unsigned yy=s->y;yy<s->y+s->h;yy++)for(unsigned xx=s->x;xx<s->x+s->w;xx++) {
            unsigned char *p=rgba+4*(yy*size+xx);
            p[0]=s->r;p[1]=s->g;p[2]=s->b;p[3]=s->a;
        }
    }
    /* A soft circular dilation preserves the source's antialiased silhouette.
     * Composite once instead of accumulating opacity at overlapping spans. */
    float radius=.3f*size/14.f;
    int reach=(int)ceilf(radius+.5f);
    float weights[9][9];
    for(int dy=-reach;dy<=reach;dy++)for(int dx=-reach;dx<=reach;dx++)
        weights[dy+reach][dx+reach]=fminf(1.f,fmaxf(0.f,radius+.5f-sqrtf((float)(dx*dx+dy*dy))));
    for(unsigned yy=0;yy<size;yy++)for(unsigned xx=0;xx<size;xx++) {
        float a=0.f;
        for(int dy=-reach;dy<=reach;dy++)for(int dx=-reach;dx<=reach;dx++) {
            int sx=(int)xx+dx,sy=(int)yy+dy;
            if(sx<0 || sy<0 || sx>=(int)size || sy>=(int)size)continue;
            float weight=weights[dy+reach][dx+reach];
            a=fmaxf(a,rgba[4*(sy*size+sx)+3]*weight);
        }
        alpha[yy*size+xx]=(unsigned char)floorf(a*.4f+.5f);
    }
    unsigned n=0;
    for(unsigned yy=0;yy<size;yy++)for(unsigned xx=0;xx<size;xx++) {
        unsigned char *p=rgba+4*(yy*size+xx);
        float a=p[3]/255.f,edge=alpha[yy*size+xx]/255.f*(1.f-a),total=a+edge;
        if(!(total>0.f))continue;
        PcInputIconSpan span={(unsigned char)xx,(unsigned char)yy,1,1,0,0,0,0};
        span.r=(unsigned char)floorf((p[0]*a+255.f*edge)/total+.5f);
        span.g=(unsigned char)floorf((p[1]*a+255.f*edge)/total+.5f);
        span.b=(unsigned char)floorf((p[2]*a+255.f*edge)/total+.5f);
        span.a=(unsigned char)floorf(total*255.f+.5f);
        if(n && spans[n-1].y==yy && spans[n-1].x+spans[n-1].w==xx &&
           spans[n-1].w<255 && spans[n-1].r==span.r && spans[n-1].g==span.g &&
           spans[n-1].b==span.b && spans[n-1].a==span.a)spans[n-1].w++;
        else spans[n++]=span;
    }
    free(rgba);free(alpha);
    PcInputIconSpan *packed=realloc(spans,n*sizeof *spans);
    if(packed)spans=packed;
    cache[slot].first=image.first;cache[slot].count=n;cache[slot].spans=spans;
    *count=n;return spans;
}
static void input_icon_image(PcInputIconImage image,float x,float y,float w,float h,uint32_t tint,unsigned pixels)
{
    extern void sub_0001A2E0(void);
    const PcInputIconSpan *source=input_icon_spans+image.first;unsigned count=image.count;
    const PcInputIconSpan *edged=input_icon_edged(image,&count);
    if(edged)source=edged;
#ifdef TSFP_KEYCAP_TEST
    (void)pixels;
#endif
#ifndef TSFP_KEYCAP_TEST
    if(tsfp_input_icon_begin(source,count,TSFP_INPUT_ICON_SIZE,pixels)) {
        extern void sub_0001B7B0(void);
        /* Native textured quad preserves the title's placement and scissor.
         * Flush it inside the texture scope, before another font draw. */
        guest_call(sub_0001B7B0,9,bits(x),bits(y),bits(x+w),bits(y+h),0u,0u,2048u,2048u,tint);
        guest_call(sub_00022FF0,0);tsfp_input_icon_end();return;
    }
#endif
    for(unsigned i=0;i<count;i++) {
        const PcInputIconSpan *s=&source[i];
        unsigned a=(unsigned)s->a*(tint&255u)/255u;
        uint32_t colour=((uint32_t)(s->r*((tint>>24)&255u)/255u)<<24)|
                        ((uint32_t)(s->g*((tint>>16)&255u)/255u)<<16)|
                        ((uint32_t)(s->b*((tint>>8)&255u)/255u)<<8)|a;
        guest_call(sub_0001A2E0,5,bits(x+w*s->x/(float)TSFP_INPUT_ICON_SIZE),bits(y+h*s->y/(float)TSFP_INPUT_ICON_SIZE),
                   bits(x+w*(s->x+s->w)/(float)TSFP_INPUT_ICON_SIZE),bits(y+h*(s->y+s->h)/(float)TSFP_INPUT_ICON_SIZE),colour);
    }
}
static void input_icon_paint(const PcKeycapCap *cap)
{
    /* The supplied PNGs include transparent margins; compensate so their
     * visible key faces remain legible beside the game's original lettering. */
    /* The profile picker reserves a shorter, fixed two-line clip. */
    PcDisplayMode output=pc_display_effective();
    unsigned width=output.width?output.width:640u,height=output.height?output.height:480u;
    float base=(cap->b-cap->y)*(cap->controller?1.15f:menu_mouse_profile_icons?1.f:1.15f);
    float limit=(cap->b-cap->y)*(menu_mouse_profile_icons?1.f:1.35f);
    float available=fmaxf(base,(float)(cap->r-cap->x)+4.f),face_scale=1.f;
#ifdef TSFP_INPUT_ICON_METRICS
    if(!cap->controller)face_scale=input_icons[cap->icon*2+!!cap->pressed].scale;
#endif
    if(input_icon_cell_height>0.f && input_icon_cell_width>0.f) {
        base=fminf(22.f,input_icon_cell_height);limit=input_icon_cell_height;
        available=input_icon_cell_width;
    }
    float h=pc_input_icon_canvas(width,height,base,limit,menu_mouse_profile_icons);
    h=pc_input_icon_fit(h*face_scale,available,height);
    if(!(h>0.f))return;
    float x=pc_input_icon_align((cap->x+cap->r-h)*.5f,height);
    float y=pc_input_icon_align((cap->y+cap->b-h)*.5f,height);
    input_icon_image(input_icons[cap->icon*2+!!cap->pressed],x,y,h,h,cap->colour,(unsigned)floorf(h*pc_input_icon_pixels_per_unit(height)+.5f));
}
