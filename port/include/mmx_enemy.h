#ifndef MMX_ENEMY_H
#define MMX_ENEMY_H

#include "mmx_routines.h"

#define OBJ_STEP 0x03u
#define OBJ_HP 0x27u
#define ENEMY_DATA_BANK 0x86u

static inline void set_a8(MmxState *s, uint8_t v) {
    s->a = (uint16_t)((s->a & 0xFF00u) | v);
}

static inline uint8_t get_a8(const MmxState *s) {
    return (uint8_t)(s->a & 0xFFu);
}

static inline void dp_set_bits(MmxState *s, uint8_t off, uint8_t bits) {
    mmx_dp_w8(s, off, (uint8_t)(mmx_dp_r8(s, off) | bits));
}

static inline void dp_clear_bits(MmxState *s, uint8_t off, uint8_t bits) {
    mmx_dp_w8(s, off, (uint8_t)(mmx_dp_r8(s, off) & (uint8_t)~bits));
}

static inline void dp_flip_bits(MmxState *s, uint8_t off, uint8_t bits) {
    mmx_dp_w8(s, off, (uint8_t)(mmx_dp_r8(s, off) ^ bits));
}

static inline uint8_t dp_inc8(MmxState *s, uint8_t off) {
    uint8_t v = (uint8_t)(mmx_dp_r8(s, off) + 1u);
    mmx_dp_w8(s, off, v);
    return v;
}

static inline uint8_t dp_dec8(MmxState *s, uint8_t off) {
    uint8_t v = (uint8_t)(mmx_dp_r8(s, off) - 1u);
    mmx_dp_w8(s, off, v);
    return v;
}

static inline void dp_add16(MmxState *s, uint8_t off, uint16_t v) {
    mmx_dp_w16(s, off, (uint16_t)(mmx_dp_r16(s, off) + v));
}

static inline void dp_negate16(MmxState *s, uint8_t off) {
    mmx_dp_w16(s, off, (uint16_t)(0u - mmx_dp_r16(s, off)));
}

static inline bool dp_minus16(const MmxState *s, uint8_t off) {
    return (mmx_dp_r16(s, off) & 0x8000u) != 0u;
}

static inline void wram_inc8(MmxState *s, uint32_t addr) {
    mmx_wram_w8(s, addr, (uint8_t)(mmx_wram_r8(s, addr) + 1u));
}

static inline uint8_t enemy_data_r8(const MmxState *s, uint16_t addr) {
    return mmx_rom_r8(s, ENEMY_DATA_BANK, addr);
}

static inline uint16_t enemy_data_r16(const MmxState *s, uint16_t addr) {
    return mmx_rom_r16(s, ENEMY_DATA_BANK, addr);
}

static inline void enemy_anim_start(MmxState *s, uint8_t anim) {
    set_a8(s, anim);
    object_anim_start(s);
}

static inline bool enemy_anim_ended(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u;
}

static inline void enemy_set_sub(MmxState *s, uint8_t sub) {
    mmx_dp_w8(s, OBJ_SUB_STATE, sub);
    mmx_dp_w8(s, OBJ_STEP, 0x00u);
}

static inline bool enemy_faces_right(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u;
}

static inline uint8_t enemy_player_side(const MmxState *s) {
    return (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
}

static inline void enemy_set_state(MmxState *s, uint8_t state) {
    mmx_dp_w8(s, OBJ_STATE, state);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
}

static inline bool enemy_shots_hit(MmxState *s) {
    enemy_test_player_shots(s);
    return get_a8(s) != 0u;
}

static inline bool enemy_out_of_hp(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_HP) & 0x7Fu) == 0u;
}

static inline void enemy_drop(MmxState *s, uint8_t kind) {
    set_a8(s, kind);
    enemy_drop_item(s);
}

static inline void enemy_sound(MmxState *s, uint8_t sound) {
    set_a8(s, sound);
    apu_queue_sound_at_object_long(s);
}

static inline uint16_t enemy_abs_diff(uint16_t a, uint16_t b) {
    return (uint16_t)((a >= b) ? a - b : b - a);
}

static inline bool enemy_player_within(const MmxState *s, uint16_t dx, uint16_t dy) {
    return enemy_abs_diff(mmx_dp_r16(s, OBJ_X_POS), mmx_wram_r16(s, WRAM_PLAYER_X_POS)) < dx &&
        enemy_abs_diff(mmx_dp_r16(s, OBJ_Y_POS), mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) < dy;
}

static inline bool enemy_on_floor(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u;
}

static inline void enemy_remember_palette(MmxState *s, uint8_t off) {
    mmx_dp_w8(s, off, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
}

static inline bool enemy_player_in_box(MmxState *s, uint16_t box) {
    uint16_t saved = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_dp_w16(s, OBJ_HITBOX, box);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    bool hit = s->c;
    mmx_dp_w16(s, OBJ_HITBOX, saved);
    return hit;
}

static inline uint8_t enemy_probe(MmxState *s, uint8_t dx, uint8_t dy) {
    mmx_dp_w8(s, OBJ_PROBE_X, dx);
    mmx_dp_w8(s, OBJ_PROBE_Y, dy);
    object_probe_tile_long(s);
    return get_a8(s);
}

#endif
