#ifndef TSFP_UI_CANVAS_H
#define TSFP_UI_CANVAS_H
#include <stdint.h>
/* Recorded alongside placement: zero restores the title's screen canvas.
 * No render target, texture size or guest device state changes. */
#define TSFP_UI_CANVAS_HINT 8
#define TSFP_UI_CANVAS_TAG 0xCA4E0000u
static inline int pc_ui_canvas_hint(int placement,uint32_t tag)
{
    unsigned w=tag&0xffffu;
    return placement==TSFP_UI_CANVAS_HINT && (tag&0xffff0000u)==TSFP_UI_CANVAS_TAG &&
        (!w || (w>=640 && w<=5120));
}
static inline float pc_ui_canvas_width(unsigned canvas,unsigned guest,int full_screen)
{ return full_screen && canvas ? (float)canvas : (float)guest; }
/* Xbox screen-space undo is (position-offset)/scale. Widen before clip-space
 * clipping, preserving the original half-pixel convention and left edge. */
static inline void pc_ui_canvas_screen(float scale[4],float offset[4],float guest,float canvas)
{
    if(guest>0 && canvas>0 && canvas!=guest) {
        float factor=canvas/guest;
        offset[0]+=scale[0]*(factor-1.f);scale[0]*=factor;
    }
}
#endif
