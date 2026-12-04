/* Optional offline visual evidence from the production layout and embedded font. */
#define PC_CHAT_REAL_FONT
#define main chat_test_main
#include "../input/multiplayer_chat.c"
#undef main
static unsigned char image[720][1280][3];
static void blend(unsigned x,unsigned y,uint32_t rgba,unsigned coverage)
{
    if(x>=1280 || y>=720)return;
    unsigned a=(rgba&255u)*coverage/255;
    for(unsigned c=0;c<3;c++){unsigned value=(rgba>>(24-c*8))&255;image[y][x][c]=(unsigned char)((value*a+image[y][x][c]*(255-a))/255);}
}
int main(int argc,char **argv)
{
    assert(argc==2);assert(!chat_test_main());all_key='Y';team_key='U';
    chat_view=(PcChatState){.magic=PC_CHAT_MAGIC,.version=1,.session=1,.count=5,.team=1};chat_typing=1;chat_channel=1;chat_scroll=0;
    const char *names[]={"Alpha","Bravo","Charlie","Alpha","Bravo"};
    const char *messages[]={"Ready when you are.","Two on the upper walkway.","Nice shot!","I'll cover the entrance.","Meet by the stairs."};
    for(unsigned i=0;i<5;i++){chat_view.rows[i].peer=i%3+1;chat_view.rows[i].channel=(i==1||i>2);snprintf(chat_view.rows[i].name,32,"%s",names[i]);snprintf(chat_view.rows[i].text,128,"%s",messages[i]);}
    snprintf(chat_draft,sizeof chat_draft,"Push together in 3...");chat_length=chat_caret=(unsigned)strlen(chat_draft);chat_feedback[0]=0;
    PcDeveloperLine commands[512];unsigned count=multiplayer_chat_lines(1280,720,commands,512);assert(count>5);
    for(unsigned y=0;y<720;y++)for(unsigned x=0;x<1280;x++){image[y][x][0]=(unsigned char)(25+y/60);image[y][x][1]=(unsigned char)(30+y/70);image[y][x][2]=(unsigned char)(34+y/80);}
    for(unsigned i=0;i<count;i++) {
        const PcDeveloperLine *r=commands+i;unsigned w=(unsigned)r->width,h=(unsigned)r->height;
        if(r->kind==PC_DEVELOPER_BOX) {for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)blend((unsigned)r->x+x,(unsigned)r->y+y,r->color,255);}
        else if(w&&h) {
            unsigned char *pixels=calloc((size_t)w*h,4);assert(pixels);unsigned used=0;
            assert(pc_developer_font_bitmap(r->text,pixels,w,h,&used,r->font_px,r->font_weight,r->font_face,r->letter_spacing));
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)blend((unsigned)r->x+x,(unsigned)r->y+y,r->color,pixels[((size_t)y*w+x)*4+3]);
            free(pixels);
        }
    }
    FILE *file=fopen(argv[1],"wb");assert(file);fprintf(file,"P6\n1280 720\n255\n");assert(fwrite(image,1,sizeof image,file)==sizeof image);assert(!fclose(file));return 0;
}
