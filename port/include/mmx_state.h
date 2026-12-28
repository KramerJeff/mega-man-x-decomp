#ifndef MMX_STATE_H
#define MMX_STATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mmx_hardware.h"

#define MMX_WRAM_SIZE 0x20000u

#define WRAM_SCRATCH 0x0000u
#define WRAM_TASK_STATE 0x0030u
#define WRAM_TASK_TIMER 0x0031u
#define WRAM_TASK_START_ADDR 0x0032u
#define WRAM_TASK_STACK 0x0036u
#define WRAM_DECOMPRESS_SET 0x0098u
#define WRAM_CURRENT_TASK 0x00A0u
#define WRAM_PALETTE_UPLOAD_FLAG 0x00A1u
#define WRAM_VRAM_CLEAR_MASK 0x00A2u
#define WRAM_VRAM_QUEUE_SIZE 0x00A3u
#define WRAM_VRAM_INLINE_QUEUE_SIZE 0x00A4u
#define WRAM_VRAM_WRAM_QUEUE_SIZE 0x00A5u
#define WRAM_PAD1_HELD 0x00A7u
#define WRAM_PAD1_PREV 0x00A9u
#define WRAM_PAD1_PRESSED 0x00ABu
#define WRAM_GAME_MODE 0x0038u
#define WRAM_GAME_SUBMODE 0x0039u
#define WRAM_GAME_MODE_STEP 0x003Au
#define WRAM_DEMO_INDEX 0xFFC7u
#define WRAM_STAGE_VRAM_VARIANT 0x1F09u
#define WRAM_PLAY_STATE 0x00D1u
#define WRAM_PLAY_SUBSTATE 0x00D2u
#define WRAM_PLAY_STEP 0x00D3u
#define WRAM_PLAY_SUBSTEP 0x00D4u
#define WRAM_PAD1_HELD_HI 0x00A8u
#define WRAM_PAD1_PREV_HI 0x00AAu
#define WRAM_PAD1_PRESSED_HI 0x00ACu
#define WRAM_PAD2_HELD 0x00ADu
#define WRAM_PAD2_PREV 0x00AFu
#define WRAM_PAD2_PRESSED 0x00B1u
#define WRAM_SCREEN_BRIGHTNESS 0x00B3u
#define WRAM_CAMERA_X 0x00B4u
#define WRAM_CAMERA_Y 0x00B6u
#define WRAM_BG2_HSCROLL 0x00B8u
#define WRAM_BG2_VSCROLL 0x00BAu
#define WRAM_BG3_HSCROLL 0x00BCu
#define WRAM_BG3_VSCROLL 0x00BEu
#define WRAM_MAIN_SCREEN_LAYERS 0x00C0u
#define WRAM_SUB_SCREEN_LAYERS 0x00C1u
#define WRAM_NMITIMEN_SHADOW 0x00C2u
#define WRAM_HDMA_ENABLE 0x00C3u
#define WRAM_SPLIT_BG2_VSCROLL 0x00C4u
#define WRAM_W12SEL_SHADOW 0x00C6u
#define WRAM_W34SEL_SHADOW 0x00C7u
#define WRAM_CGWSEL_SHADOW 0x00C9u
#define WRAM_CGADSUB_SHADOW 0x00CAu
#define WRAM_COLDATA_RED 0x00CBu
#define WRAM_COLDATA_GREEN 0x00CCu
#define WRAM_COLDATA_BLUE 0x00CDu
#define WRAM_TMW_SHADOW 0x00CEu
#define WRAM_TSW_SHADOW 0x00CFu
#define WRAM_BGMODE_SHADOW 0x00D0u
#define WRAM_SPRITE_LIST_COUNTS 0x00E7u
#define WRAM_DECOMPRESS_BUSY 0x00F4u
#define WRAM_DECOMPRESS_DEST 0x00F8u
#define WRAM_PALETTE_BUFFER 0x0300u
#define WRAM_VRAM_QUEUE 0x0500u
#define WRAM_VRAM_INLINE_QUEUE 0x0600u
#define WRAM_OAM_BUFFER 0x0700u
#define WRAM_SPRITE_LISTS 0x0920u
#define WRAM_HDMA_CHANNEL_TABLE 0x0AA1u
#define WRAM_HDMA_TABLE_SHOWN 0x0AD2u
#define WRAM_HDMA_TABLE_NEXT 0x0B22u
#define WRAM_APU_QUEUE 0x0B72u
#define WRAM_STAGE_COLLISION_PTR 0x0B92u
#define WRAM_STAGE_LAYER1_BLOCKS_PTR 0x0B95u
#define WRAM_STAGE_LAYER2_BLOCKS_PTR 0x0B98u
#define WRAM_FRAME_COUNTER_LOADING 0x0B9Bu
#define WRAM_FRAME_COUNTER_EFFECTIVE 0x0B9Cu
#define WRAM_GAME_RUN_FLAG 0x0B9Du
#define WRAM_FRAME_COUNTER_TRUE 0x0B9Eu
#define WRAM_IRQ_PENDING 0x0BA0u
#define WRAM_NMI_FRAME_MODE 0x0BA1u
#define WRAM_IRQ_MODE 0x0BA2u
#define WRAM_APU_QUEUE_WRITE 0x0BA3u
#define WRAM_APU_QUEUE_READ 0x0BA4u
#define WRAM_MENU_SPLIT_LAYERS 0x0BA5u
#define WRAM_PRNG 0x0BA6u
#define WRAM_PLAYER_SUB_STATE 0x0BAAu
#define WRAM_PLAYER_STEP 0x0BABu
#define WRAM_PLAYER_X_SUB 0x0BACu
#define WRAM_PLAYER_Y_SUB 0x0BAFu
#define WRAM_PLAYER_X_POS 0x0BADu
#define WRAM_PLAYER_Y_POS 0x0BB0u
#define WRAM_PLAYER_X_SPEED 0x0BC2u
#define WRAM_PLAYER_Y_SPEED 0x0BC4u
#define WRAM_PLAYER_GRAVITY 0x0BC6u
#define WRAM_PLAYER_HIT_DAMAGE 0x0BCEu
#define WRAM_PLAYER_HEALTH 0x0BCFu
#define WRAM_PLAYER_TERRAIN_FLAGS 0x0BD3u
#define WRAM_PLAYER_CONTACT_FLAGS 0x0BD4u
#define WRAM_PLAYER_SOLID_FLAGS 0x0C06u
#define WRAM_PLAYER_HURT_TIMER 0x0BD7u
#define WRAM_PLAYER_INVULNERABLE 0x0BD8u
#define WRAM_PLAYER_WEAPON 0x0BDBu
#define WRAM_PLAYER_SHOT_COUNT 0x0BDDu
#define WRAM_PLAYER_PAD_DATA 0x0BDEu
#define WRAM_PLAYER_CHARGE_STATE 0x0C00u
#define WRAM_CHARGE_LEVEL 0x0C03u
#define WRAM_PLAYER_MAX_FALL_SPEED 0x0C07u
#define WRAM_PLAYER_DASH_SHOT_COUNT 0x0C0Bu
#define WRAM_PLAYER_SHOT_LIMIT 0x0C0Fu
#define WRAM_PLAYER_FACING 0x0C11u
#define WRAM_PLAYER_SAVED_SUB_STATE 0x0C12u
#define WRAM_PLAYER_HIT_RECOVERY_TIMER 0x0C13u
#define WRAM_PLAYER_SAVED_SUB_STATE_1C 0x0C15u
#define WRAM_PLAYER_SCRIPT_HOLD 0x0C16u
#define WRAM_PLAYER_UNDERWATER 0x0C18u
#define WRAM_PLAYER_CHARGE_SHOT_COUNT 0x0C25u
#define WRAM_PLAYER_KNOCKDOWN_TIMER 0x0C2Du
#define WRAM_PLAYER_SUB_FLAGS_2E 0x0C2Fu
#define WRAM_PLAYER_CONTACT_IMMUNE 0x0C30u
#define WRAM_PLAYER_SHOT_INVULNERABLE 0x0C31u
#define WRAM_PLAYER_HIT_IMMUNE 0x0C32u
#define WRAM_PLAYER_HADOUKEN_COUNT 0x0C35u
#define WRAM_OBJ_LIST_0C38 0x0C38u
#define WRAM_RIDE_ARMOR_EXISTS 0x0E18u
#define WRAM_RIDE_ARMOR_X_POS 0x0E1Du
#define WRAM_RIDE_ARMOR_Y_POS 0x0E20u
#define WRAM_RIDE_ARMOR_HEADING 0x0E4Bu
#define WRAM_OBJ_CAMERA_X 0x1E4Du
#define WRAM_OBJ_CAMERA_Y 0x1E50u
#define WRAM_CAMERA_PREV_X 0x1E6Au
#define WRAM_CAMERA_PREV_Y 0x1E6Cu
#define WRAM_CAMERA_SHAKE_FLAGS 0x1E78u
#define WRAM_CAMERA_SHAKE_X_TIME 0x1E79u
#define WRAM_CAMERA_SHAKE_Y_TIME 0x1E7Au
#define WRAM_CAMERA_SHAKE_X_PERIOD 0x1E7Eu
#define WRAM_CAMERA_SHAKE_Y_PERIOD 0x1E7Fu
#define WRAM_CAMERA_SHAKE_X_COUNT 0x1E80u
#define WRAM_CAMERA_SHAKE_Y_COUNT 0x1E81u
#define WRAM_CAMERA_SHAKE_X_AMOUNT 0x1E82u
#define WRAM_CAMERA_SHAKE_Y_AMOUNT 0x1E83u
#define WRAM_CAMERA_SHAKE_X_SIGN 0x1E84u
#define WRAM_CAMERA_SHAKE_Y_SIGN 0x1E85u
#define WRAM_BG2_CAMERA_STATE 0x1E89u
#define WRAM_BG2_CAMERA_X 0x1E8Du
#define WRAM_BG2_CAMERA_Y 0x1E90u
#define WRAM_STAGE_PALETTE_VARIANT 0x1F0Au
#define WRAM_SHOT_FIRED_TYPE 0x1F0Du
#define WRAM_OBJ_HOLD_PLAYER_SHOTS 0x1F13u
#define WRAM_OBJ_HOLD_ENEMY_SHOTS 0x1F14u
#define WRAM_OBJ_HOLD_ENEMIES 0x1F15u
#define WRAM_OBJ_HOLD_ITEMS 0x1F16u
#define WRAM_OBJ_HOLD_1928 0x1F17u
#define WRAM_OBJ_HOLD_1D08 0x1F18u
#define WRAM_OBJ_SKIP_PLAYER 0x1F19u
#define WRAM_PALETTE_CYCLE_HOLD 0x1F1Au
#define WRAM_STAGE_EXIT 0x1F23u
#define WRAM_PAUSE_REQUEST 0x1F24u
#define WRAM_VRAM_DMA_LOAD 0x1F25u
#define WRAM_BG2_SLIDE_ACTIVE 0x1F27u
#define WRAM_SPLIT_TOP 0x1F28u
#define WRAM_SPLIT_BOTTOM 0x1F2Au
#define WRAM_BG2_ANCHOR_OBJECT 0x1F2Eu
#define WRAM_LEVEL_ID 0x1F7Au
#define WRAM_SIGMA_PROGRESS 0x1F7Bu
#define WRAM_STORY_FLAGS 0x1F7Cu
#define WRAM_CAPSULE_VISIT_COUNT 0x1F7Eu
#define WRAM_ENDING_FLAG 0x1F7Fu
#define WRAM_LIVES 0x1F80u
#define WRAM_STAGE_GFX_VARIANT 0x1F08u
#define WRAM_CHECKPOINT 0x1F81u
#define WRAM_SUB_TANKS 0x1F83u
#define WRAM_WEAPON_ENERGY 0x1F87u
#define WRAM_UPGRADE_FLAGS 0x1F99u
#define WRAM_MAX_HEALTH 0x1F9Au
#define WRAM_INTRO_STAGE_DONE 0x1F9Bu
#define WRAM_HEART_TANK_FLAGS 0x1F9Cu
#define WRAM_BOSS_INTRO_SKIPPED 0x1FA0u
#define WRAM_BG_DRAW_VRAM_BASE 0x1FA1u
#define WRAM_BG_DRAW_X 0x1FA3u
#define WRAM_BG_DRAW_Y 0x1FA5u
#define WRAM_BG_DRAW_PREV_X 0x1FA7u
#define WRAM_BG_DRAW_PREV_Y 0x1FA9u
#define WRAM_BG_DRAW_BLOCK_MAP 0x1FABu
#define WRAM_BG_DRAW_BLOCK_DATA 0x1FADu
#define WRAM_BG_DRAW_SCREEN_MAP 0x1FB0u
#define WRAM_COPY_CHECK_SPAWN_COUNT 0x1F9Du
#define WRAM_COPY_CHECK_STATE_COUNT 0x1F9Eu
#define WRAM_COPY_CHECK_DAMAGE_COUNT 0x1F9Fu
#define WRAM_LAYER1_BLOCK_MAP 0x2000u
#define WRAM_LAYER1_SCREEN_MAP 0xE800u
#define WRAM_LAYER2_SCREEN_MAP 0xEC00u
#define WRAM_VRAM_WRAM_QUEUE 0xF000u
#define WRAM_STAGE_OBJECT_RECORDS 0xFA02u
#define WRAM_BUTTON_CONFIG 0xFFC0u
#define WRAM_MUSIC_TEST 0xFFC8u
#define WRAM_SOUND_TEST 0xFFC9u
#define WRAM_STEREO_COMMAND 0xFFCAu
#define WRAM_LAST_PASSWORD 0xFFCBu
#define WRAM_SOUND_DRIVER_LOADED 0xFFFFu
#define WRAM_APU_LOADED_SONG 0xFFFDu
#define WRAM_APU_HANDSHAKE 0xFFFEu
#define WRAM_GFX_SET_DEST 0x18000u
#define WRAM_GFX_SET_VRAM 0x18200u
#define WRAM_GFX_SET_ATTR 0x18300u
#define WRAM_DEMO_STATE 0x18400u

#define TASK_FREE 0x00u
#define TASK_CREATED 0x01u
#define TASK_SLEEPING 0x02u
#define TASK_RUNNING 0x03u

#define PLAYER_STEP 0x03u
#define PLAYER_PREV_Y 0x24u
#define PLAYER_HEALTH 0x27u
#define PLAYER_CONTACT_FLAGS 0x2Cu
#define PLAYER_FLOOR_SNAP_OFF 0x2Fu
#define PLAYER_INVULNERABLE 0x30u
#define PLAYER_WEAPON 0x33u
#define PLAYER_SHOT_COUNT 0x35u
#define PLAYER_PAD 0x36u
#define PLAYER_SHOOT_POSE_TIMER 0x50u
#define PLAYER_DASH_TIMER 0x52u
#define PLAYER_DASH_MOMENTUM 0x55u
#define PLAYER_DASH_KICK_TIMER 0x56u
#define PLAYER_CHARGE_TIMER 0x57u
#define PLAYER_CHARGE_STATE 0x58u
#define PLAYER_SHOT_LEVEL 0x59u
#define PLAYER_CHARGE_FLASH_TIMER 0x5Au
#define PLAYER_CHARGE_LEVEL 0x5Bu
#define PLAYER_RUN_SPEED 0x5Cu
#define PLAYER_SOLID_FLAGS 0x5Eu
#define PLAYER_MAX_FALL_SPEED 0x5Fu
#define PLAYER_DASH_SHOT_COUNT 0x63u
#define PLAYER_TERRAIN_OFF 0x64u
#define PLAYER_SHOT_LIMIT 0x67u
#define PLAYER_FACING 0x69u
#define PLAYER_HIT_RECOVERY_TIMER 0x6Bu
#define PLAYER_SCRIPT_HOLD 0x6Eu
#define PLAYER_SHOOT_ANIM_OFFSET 0x6Fu
#define PLAYER_UNDERWATER 0x70u
#define PLAYER_LOW_HEALTH_ANIM 0x73u
#define PLAYER_PUSH_X_SPEED 0x79u
#define PLAYER_CHARGE_SHOT_COUNT 0x7Du
#define PLAYER_HADOUKEN_STEP 0x7Fu
#define PLAYER_HADOUKEN_TIMER 0x80u
#define PLAYER_COPY_CHECK_COUNT 0x83u
#define PLAYER_KNOCKDOWN_TIMER 0x85u
#define PLAYER_CONTACT_IMMUNE 0x88u
#define PLAYER_SHOT_INVULNERABLE 0x89u
#define PLAYER_HIT_IMMUNE 0x8Au
#define PLAYER_FORCED_PAD 0x8Cu
#define PLAYER_HADOUKEN_COUNT 0x8Du

#define OBJ_ACTIVE 0x00u
#define OBJ_STATE 0x01u
#define OBJ_SUB_STATE 0x02u
#define OBJ_X_SUB 0x04u
#define OBJ_X_POS 0x05u
#define OBJ_Y_SUB 0x07u
#define OBJ_Y_POS 0x08u
#define OBJ_TYPE 0x0Au
#define OBJ_PARAM 0x0Bu
#define OBJ_SPAWN_FLAG_ADDR 0x0Cu
#define OBJ_SCREEN_FLAGS 0x0Eu
#define OBJ_ANIM_FLAGS 0x0Fu
#define OBJ_GFX_SET 0x10u
#define OBJ_ATTR 0x11u
#define OBJ_SPRITE_LIST 0x12u
#define OBJ_ANIM_TIMER 0x13u
#define OBJ_ANIM_STEP 0x14u
#define OBJ_ANIM 0x16u
#define OBJ_FRAME 0x17u
#define OBJ_TILE_BASE 0x18u
#define OBJ_X_SPEED 0x1Au
#define OBJ_Y_SPEED 0x1Cu
#define OBJ_GRAVITY 0x1Eu
#define OBJ_X_ACCEL 0x1Fu
#define OBJ_HITBOX 0x20u
#define OBJ_PREV_X 0x22u
#define OBJ_PREV_Y 0x24u
#define OBJ_PROBE_X 0x29u
#define OBJ_PROBE_Y 0x2Au
#define OBJ_TERRAIN_FLAGS 0x2Bu
#define OBJ_WALL_TILE 0x2Du
#define OBJ_VERTICAL_TILE 0x2Eu
#define OBJ_SPRITE_SET 0x31u

#define RIDE_ARMOR_FLAGS 0x0Au
#define RIDE_ARMOR_TAP_TIMER 0x0Cu
#define RIDE_ARMOR_TAP_DIR 0x0Du
#define ARMOR_HEALTH 0x27u
#define ARMOR_EFFECT_COUNT 0x31u
#define ARMOR_FACING 0x33u
#define RIDE_ARMOR_PAD_HELD 0x36u
#define RIDE_ARMOR_PAD_PRESSED 0x3Au
#define RIDE_ARMOR_DESTROY_STEP 0x3Eu
#define RIDE_ARMOR_KNOCKBACK_STEP 0x40u

typedef struct {
    void *ctx;
    uint8_t (*read)(void *ctx, uint8_t port);
    void (*write)(void *ctx, uint8_t port, uint8_t value);
} MmxApu;

typedef struct MmxState MmxState;

typedef struct {
    void *ctx;
    uint8_t (*read)(void *ctx, const MmxState *s, uint16_t reg);
    void (*write)(void *ctx, MmxState *s, uint16_t reg, uint8_t value);
} MmxBus;

typedef struct {
    void *ctx;
    void (*start)(void *ctx, MmxState *s, uint8_t slot);
    void (*resume)(void *ctx, MmxState *s, uint8_t slot);
    void (*pause)(void *ctx, MmxState *s);
    bool (*wait_frame)(void *ctx, MmxState *s);
    bool (*frame_over)(void *ctx, MmxState *s);
} MmxTaskHost;

struct MmxState {
    uint8_t wram[MMX_WRAM_SIZE];
    const uint8_t *rom;
    size_t rom_size;
    const MmxApu *apu;
    const MmxBus *bus;
    const MmxTaskHost *tasks;
    bool frame_restart;
    uint16_t a;
    uint16_t x;
    uint16_t y;
    uint16_t dp;
    uint16_t sp;
    uint8_t db;
    uint8_t pb;
    bool c;
    bool z;
    bool v;
    bool n;
    bool m8;
    bool x8;
};

static inline uint8_t mmx_reg_r8(const MmxState *s, uint16_t reg) {
    return s->bus->read(s->bus->ctx, s, reg);
}

static inline uint16_t mmx_reg_r16(const MmxState *s, uint16_t reg) {
    uint16_t lo = mmx_reg_r8(s, reg);
    return (uint16_t)(lo | (mmx_reg_r8(s, (uint16_t)(reg + 1u)) << 8));
}

static inline void mmx_reg_w8(MmxState *s, uint16_t reg, uint8_t value) {
    s->bus->write(s->bus->ctx, s, reg, value);
}

static inline void mmx_reg_w16(MmxState *s, uint16_t reg, uint16_t value) {
    mmx_reg_w8(s, reg, (uint8_t)value);
    mmx_reg_w8(s, (uint16_t)(reg + 1u), (uint8_t)(value >> 8));
}

static inline uint8_t mmx_wram_r8(const MmxState *s, uint32_t addr) {
    return s->wram[addr & 0x1FFFFu];
}

static inline uint16_t mmx_wram_r16(const MmxState *s, uint32_t addr) {
    uint16_t lo = s->wram[addr & 0x1FFFFu];
    uint16_t hi = s->wram[(addr + 1u) & 0x1FFFFu];
    return (uint16_t)(lo | (hi << 8));
}

static inline void mmx_wram_w8(MmxState *s, uint32_t addr, uint8_t val) {
    s->wram[addr & 0x1FFFFu] = val;
}

static inline void mmx_wram_w16(MmxState *s, uint32_t addr, uint16_t val) {
    s->wram[addr & 0x1FFFFu] = (uint8_t)(val & 0xFFu);
    s->wram[(addr + 1u) & 0x1FFFFu] = (uint8_t)(val >> 8);
}

static inline uint8_t mmx_dp_r8(const MmxState *s, uint8_t off) {
    return s->wram[(uint16_t)(s->dp + off)];
}

static inline uint16_t mmx_dp_r16(const MmxState *s, uint8_t off) {
    uint16_t a0 = (uint16_t)(s->dp + off);
    uint16_t a1 = (uint16_t)(a0 + 1u);
    return (uint16_t)(s->wram[a0] | ((uint16_t)s->wram[a1] << 8));
}

static inline void mmx_dp_w8(MmxState *s, uint8_t off, uint8_t val) {
    s->wram[(uint16_t)(s->dp + off)] = val;
}

static inline void mmx_dp_w16(MmxState *s, uint8_t off, uint16_t val) {
    uint16_t a0 = (uint16_t)(s->dp + off);
    uint16_t a1 = (uint16_t)(a0 + 1u);
    s->wram[a0] = (uint8_t)(val & 0xFFu);
    s->wram[a1] = (uint8_t)(val >> 8);
}

static inline uint8_t mmx_rom_r8(const MmxState *s, uint8_t bank, uint16_t addr) {
    uint32_t b = bank & 0x7Fu;
    uint32_t off = (b * 0x8000u) + (addr & 0x7FFFu);
    if (off >= s->rom_size) {
        return 0;
    }
    return s->rom[off];
}

static inline uint16_t mmx_rom_r16(const MmxState *s, uint8_t bank, uint16_t addr) {
    uint16_t lo = mmx_rom_r8(s, bank, addr);
    uint16_t hi = mmx_rom_r8(s, bank, (uint16_t)(addr + 1u));
    return (uint16_t)(lo | (hi << 8));
}

static inline uint8_t mmx_bus_r8(const MmxState *s, uint8_t bank, uint16_t addr) {
    if (bank == 0x7Eu || ((bank & 0x40u) == 0u && addr < 0x2000u)) {
        return mmx_wram_r8(s, addr);
    }
    if (bank == 0x7Fu) {
        return mmx_wram_r8(s, 0x10000u + addr);
    }
    return mmx_rom_r8(s, bank, addr);
}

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

#endif
