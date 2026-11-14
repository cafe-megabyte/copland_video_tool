#ifndef COPLAND_SOUNDTRACK_H
#define COPLAND_SOUNDTRACK_H

/* Suggested reveal start and fixed final-accent onset, in seconds from audible start. */
#define COPLAND_SOUND_REVEAL_START 0.878
#define COPLAND_SOUND_REVEAL_END 14.283
/* Loud phase of the final accent after its onset, in seconds. The last grids
   sharpen to the full image during this time. */
#define COPLAND_SOUND_SHARPEN 0.17

/* Measured from assets/copland-theme.m4a on every build, excluding AAC padding. */
#include "soundtrack-audio.h"

#endif
