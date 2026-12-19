#ifndef MMX_ROUTINES_H
#define MMX_ROUTINES_H

#include "mmx_state.h"

void prng_next(MmxState *s);

void distance_long(MmxState *s);

void object_apply_accel_down_left(MmxState *s);
void object_apply_accel_down_right(MmxState *s);
void object_apply_accel_up_left(MmxState *s);
void object_apply_accel_up_right(MmxState *s);
void object_apply_accel_down(MmxState *s);
void object_apply_accel_up(MmxState *s);
void object_apply_speed(MmxState *s);
void object_apply_speed_x(MmxState *s);
void object_apply_speed_y(MmxState *s);

void object_find_free_indexed(MmxState *s);
void item_table_find_free(MmxState *s);
void obj_list_1928_find_free(MmxState *s);
void obj_list_0c98_find_free(MmxState *s);
void obj_list_1d08_find_free(MmxState *s);
void enemy_table_find_free(MmxState *s);
void player_shot_table_find_free(MmxState *s);
void enemy_shot_table_find_free(MmxState *s);
void object_delete_mark_record(MmxState *s);
void object_delete(MmxState *s);
void object_delete_keep_record(MmxState *s);
void object_delete_clear_2c(MmxState *s);

#endif
