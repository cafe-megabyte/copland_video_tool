#ifndef COPLAND_TIMELINE_H
#define COPLAND_TIMELINE_H
#include "reveal.h"
#include "soundtrack.h"
typedef struct {
    double duration, fps;
    int start_size;
    CoplandEasing easing;
    const CoplandKeyframe *keyframes;
    int keyframe_count, blank_frames, reveal_frames, hold_frames, total_frames;
    double total_duration, reveal_end;
    double source_start;
    /* Sound mode: the accent frame shows grid accent_size, reached on the
       curve at time sound_cut (0: off). The frames before it are stretched to
       end there; the next sharpen_frames frames shrink the grid geometrically
       to the full image during the accent's loud phase. */
    double sound_cut, accent_size;
    int sharpen_frames;
} CoplandTimeline;
/* Grid at the accent onset: the box's longer side / divisor, at least 2. */
#define COPLAND_SOUND_ACCENT_DIVISOR 256
#define COPLAND_SOUND_MIN_ACCENT_SIZE 2
int copland_timeline_init(CoplandTimeline *timeline, double duration, double fps,
                         double blank, double hold, int start_size, CoplandEasing easing,
                         const CoplandKeyframe *keyframes, int count);
/* box_side is the longer side of the reveal box in pixels. */
int copland_timeline_init_sound(CoplandTimeline *timeline, double fps, double blank, double hold,
                               int start_size, CoplandEasing easing, int box_side);
/* Trim only the initially invisible part of a sound reveal. RGB inputs and the
   box must already be prepared; frame and scratch are width * height * 3 bytes.
   Images below the contrast threshold keep their original timing. */
#define COPLAND_SOUND_VISIBLE_CONTRAST 8
void copland_timeline_align_sound_start(CoplandTimeline *timeline,
                                       const uint8_t *source, const uint8_t *base,
                                       uint8_t *frame, uint8_t *scratch,
                                       int width, int height, CoplandBox box);
/* Curve time shown by pre-accent animation frame index (0 = first reveal
   frame) before visible-start alignment. */
double copland_sound_frame_time(const CoplandTimeline *timeline, int animation);
/* Returns base (0), animated (1), final (2), or invalid (-1). */
int copland_frame_state(const CoplandTimeline *timeline, int index, double *size);
#endif
