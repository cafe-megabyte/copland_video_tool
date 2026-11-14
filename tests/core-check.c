#include "../core/image.h"
#include "../core/timeline.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REQUIRE(v) do { if (!(v)) { fprintf(stderr,"Core check failed at %d\n",__LINE__); return 1; } } while(0)
int main(void) {
    uint8_t rgba[5*3*4], rgb[5*3*3], base[5*3*3], frame[5*3*3], scratch[5*3*3], out[6*4*4], bg[3];
    for (int i=0;i<15;i++) { rgba[i*4]=i*13; rgba[i*4+1]=210-i*5; rgba[i*4+2]=i*7; rgba[i*4+3]=255; }
    CoplandBox b; REQUIRE(copland_prepare_image(rgba,rgb,5,3,0,0,&b,20,0,bg));
    REQUIRE(b.x1==5 && b.y1==3 && bg[1]==210);
    CoplandTimeline t;
    REQUIRE(copland_timeline_init(&t,9,30,.1,1,5,0,NULL,0)); REQUIRE(t.total_frames==304);
    double size; REQUIRE(copland_frame_state(&t,0,&size)==0 && copland_frame_state(&t,303,&size)==2);
    REQUIRE(!copland_timeline_init(&t,NAN,30,0,0,5,0,NULL,0));
    const CoplandKeyframe keys[]={{0,5},{.23,2},{.61,1}};
    REQUIRE(!copland_timeline_init(&t,9,0,0,0,5,0,keys,3));
    const double sound_rates[]={1,24,29.97,30,60,120};
    for (int i=0;i<6;i++) {
        double fps=sound_rates[i];
        REQUIRE(copland_timeline_init_sound(&t,fps,COPLAND_SOUND_REVEAL_START,0,5,COPLAND_LINEAR,5));
        REQUIRE(t.total_frames==(int)ceil(COPLAND_SOUND_DURATION*fps));
        REQUIRE(fabs(t.reveal_end-COPLAND_SOUND_REVEAL_END)<=.5/fps+1e-10);
        REQUIRE(fabs(t.blank_frames/fps-COPLAND_SOUND_REVEAL_START)<=.5/fps+1e-10);
        if(t.blank_frames) REQUIRE(copland_frame_state(&t,t.blank_frames-1,&size)==0);
        REQUIRE(copland_frame_state(&t,t.blank_frames,&size)==1 && size==5);
        int cue=t.blank_frames+t.reveal_frames-1, sharpen=(int)nearbyint(COPLAND_SOUND_SHARPEN*fps);
        /* Box side 5: accent grid 2, then sharpen during the accent's loud phase. */
        REQUIRE(t.accent_size==COPLAND_SOUND_MIN_ACCENT_SIZE && t.sharpen_frames==sharpen && t.sound_cut>0);
        REQUIRE(copland_frame_state(&t,cue-1,&size)==1 && size>2);
        if(sharpen) {
            REQUIRE(copland_frame_state(&t,cue,&size)==1 && size==2);
            for(int k=1;k<sharpen;k++) { double previous=size; REQUIRE(copland_frame_state(&t,cue+k,&size)==1 && size<previous && size>1); }
        }
        REQUIRE(copland_frame_state(&t,cue+sharpen,&size)==2 && size==1);
        REQUIRE(copland_frame_state(&t,t.total_frames-1,&size)>=1 && size==1);
        REQUIRE(t.total_duration==COPLAND_SOUND_DURATION && t.total_duration>(t.total_frames-1)/fps);
        const double leads[]={0,COPLAND_SOUND_REVEAL_END/2,(cue-.6)/fps};
        for(int j=0;j<3;j++) {
            REQUIRE(copland_timeline_init_sound(&t,fps,leads[j],0,5,COPLAND_LINEAR,5));
            REQUIRE(t.blank_frames==(int)nearbyint(leads[j]*fps));
            REQUIRE(t.blank_frames+t.reveal_frames-1==cue);
            REQUIRE(t.total_frames==(int)ceil(COPLAND_SOUND_DURATION*fps));
            REQUIRE(t.total_duration==COPLAND_SOUND_DURATION);
            if(t.blank_frames) REQUIRE(copland_frame_state(&t,t.blank_frames-1,&size)==0);
            REQUIRE(copland_frame_state(&t,t.blank_frames,&size)==1 && size==5);
            REQUIRE(copland_frame_state(&t,cue,&size)==(sharpen?1:2) && size==(sharpen?2:1));
            REQUIRE(copland_frame_state(&t,cue+sharpen,&size)==2 && size==1);
        }
        REQUIRE(!copland_timeline_init_sound(&t,fps,(cue-.1)/fps,0,5,0,5));
        const double minimum_hold=COPLAND_SOUND_DURATION-cue/fps;
        const double holds[]={0,minimum_hold/2,minimum_hold+2.345};
        for(int j=0;j<3;j++) {
            REQUIRE(copland_timeline_init_sound(&t,fps,0,holds[j],5,COPLAND_LINEAR,5));
            REQUIRE(t.total_duration==(j<2?COPLAND_SOUND_DURATION:cue/fps+holds[j]));
            REQUIRE(t.total_frames==(int)ceil(t.total_duration*fps));
            REQUIRE(t.reveal_end==cue/fps);
            REQUIRE(copland_frame_state(&t,t.total_frames-1,&size)>=1 && size==1);
        }
    }
    REQUIRE(!copland_timeline_init_sound(&t,.5,0,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,NAN,0,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,1e10,0,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,-1,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,NAN,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,INFINITY,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,COPLAND_SOUND_REVEAL_END,0,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,0,-1,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,0,NAN,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,0,INFINITY,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,0,1e308,5,0,5));
    REQUIRE(!copland_timeline_init_sound(&t,60,0,0,5,0,0));
    /* Accent grid follows the box size, not a custom start size. */
    REQUIRE(copland_timeline_init_sound(&t,60,0,0,1024,COPLAND_LINEAR,1024) && t.accent_size==4 && t.sharpen_frames==10);
    REQUIRE(copland_timeline_init_sound(&t,60,0,0,50,COPLAND_LINEAR,1024) && t.accent_size==4);
    REQUIRE(copland_timeline_init_sound(&t,60,0,0,548,COPLAND_LINEAR,548) && t.accent_size==548/256.0);
    REQUIRE(copland_timeline_init_sound(&t,60,0,0,7680,COPLAND_LINEAR,7680) && t.accent_size==30);
    REQUIRE(copland_timeline_init_sound(&t,60,0,0,4,COPLAND_LINEAR,1024) && t.sound_cut==0 && t.sharpen_frames==0);
    {   int cue=t.blank_frames+t.reveal_frames-1;
        REQUIRE(copland_frame_state(&t,cue,&size)==1 && size==1 && copland_frame_state(&t,cue+1,&size)==2); }
    uint8_t transparent[4]={0,0,0,0}, dest[3], color[3];
    REQUIRE(copland_prepare_image(transparent,dest,1,1,0,0,&b,20,0,color) && dest[0]==255);
    REQUIRE(!copland_prepare_image(transparent,dest,1,1,0,1,&b,20,0,color));
    uint8_t alpha[4]={128,32,0,128};
    color[0]=color[1]=color[2]=255;
    REQUIRE(copland_prepare_image(alpha,dest,1,1,0,0,&b,20,1,color) && dest[0]==191 && dest[1]==143);
    // Independent native fixture for all frames; browser uses the public adapter.
    FILE *f=fopen("build/internal/tests/native-frames.json","w"); REQUIRE(f);
    fprintf(f,"[\n"); int first=1;
    for(int mode=0;mode<30;mode++) {
        b=(CoplandBox){1,0,4,3}; color[0]=23;color[1]=51;color[2]=99;
        REQUIRE(copland_prepare_image(rgba,rgb,5,3,0,mode==5?1:2,&b,20,1,color));
        copland_make_base(rgb,base,5,3,b,color);
        REQUIRE(copland_timeline_init(&t,.61,29.97,.05,.1,5,(CoplandEasing)(mode%4),mode==4?keys:NULL,mode==4?3:0));
        if(mode>=6) REQUIRE(copland_timeline_init_sound(&t,sound_rates[(mode-6)%6],
            mode<12?COPLAND_SOUND_REVEAL_START:mode<18?0:COPLAND_SOUND_REVEAL_END/2,
            mode<24?0:COPLAND_SOUND_DURATION-COPLAND_SOUND_REVEAL_END+2.345,5,(CoplandEasing)(mode%4),5));
        if(mode>=6) copland_timeline_align_sound_start(&t,rgb,base,frame,scratch,5,3,b);
        for(int i=0;i<t.total_frames;i++) {
            int state=copland_frame_state(&t,i,&size); const uint8_t *pixels=state==0?base:rgb;
            if(state==1) {
                if(!t.keyframe_count && size<=16) copland_render_smooth_frame(rgb,base,frame,scratch,5,3,b,size);
                else copland_render_frame(rgb,base,frame,5,3,b,(int)lrint(size));
                pixels=frame;
            }
            copland_pack_rgba(pixels,out,5,3,color);
            if(!first) fprintf(f,",\n"); first=0;
            fprintf(f,"{\"mode\":%d,\"index\":%d,\"count\":%d,\"hex\":\"",mode,i,t.total_frames);
            for(size_t j=0;j<sizeof(out);j++) fprintf(f,"%02x",out[j]); fprintf(f,"\"}");
        }
    }
    fprintf(f,"\n]\n"); fclose(f); puts("Native core: alpha, regions, timeline and native reference frames passed."); return 0;
}
