#ifndef MMX_OBJECTS_H
#define MMX_OBJECTS_H

#include "mmx_routines.h"

typedef void (*ObjectUpdate)(MmxState *s);

extern const ObjectUpdate item_types[23];
extern const ObjectUpdate obj_1928_types[70];
extern const ObjectUpdate obj_0c38_types[1];
extern const ObjectUpdate obj_1d08_types[35];
extern const ObjectUpdate player_shot_types[30];
extern const ObjectUpdate obj_0c98_types[4];
extern const ObjectUpdate enemy_shot_types[51];
extern const ObjectUpdate enemy_types[108];

#endif
