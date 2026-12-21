#ifndef MMX_BOSS_H
#define MMX_BOSS_H

#include "mmx_enemy.h"

#define WRAM_MUSIC_ON 0x1F26u
#define WRAM_BOSS_SLOT 0x1F0Eu
#define WRAM_BOSS_DEFEATED 0x1F0Cu
#define WRAM_SHOT_HIT_KIND 0x1F1Du
#define BOSS_FULL_HP 0x20u

static inline void boss_play_song(MmxState *s, uint8_t song) {
    set_a8(s, song);
    apu_play_song_long(s);
}

static inline void boss_play_song_if_on(MmxState *s, uint8_t song) {
    if (mmx_wram_r8(s, WRAM_MUSIC_ON) != 0u) {
        boss_play_song(s, song);
    }
}

static inline void boss_command(MmxState *s, uint8_t command, uint8_t param) {
    set_a8(s, command);
    s->y = param;
    apu_queue_command_long(s);
}

static inline void boss_sound(MmxState *s, uint8_t sound) {
    set_a8(s, sound);
    apu_queue_sound_long(s);
}

static inline uint8_t boss_hp(const MmxState *s) {
    return (uint8_t)(mmx_dp_r8(s, OBJ_HP) & 0x7Fu);
}

static inline bool boss_player_dead(const MmxState *s) {
    return (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u;
}

static inline void boss_change_step(MmxState *s, uint8_t step, uint8_t anim) {
    mmx_dp_w8(s, OBJ_STEP, step);
    enemy_anim_start(s, anim);
}

static inline bool boss_take_frame_event(MmxState *s) {
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
    return (frame & 0x80u) != 0u;
}

static inline void boss_leave_after_defeat(MmxState *s, uint8_t song) {
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
        boss_play_song(s, song);
        boss_command(s, 0xF5u, 0x03u);
    }
    object_delete_keep_record(s);
}

#endif
