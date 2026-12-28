#ifndef MMX_FRAME_TIMING_H
#define MMX_FRAME_TIMING_H

#include <stdint.h>

typedef enum {
    FRAME_PLAYED,
    FRAME_LAGGED,
    FRAME_DROPPED
} FrameKind;

typedef struct {
    FrameKind kind;
    uint32_t cut;
} FrameTiming;

#endif
