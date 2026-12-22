#include "mmx_enemy.h"

#define PASSWORD_DIGITS 12u
#define PASSWORD_CODES 0x0Cu
#define PASSWORD_TYPED 0x18u
#define PASSWORD_PACKED 0x18u
#define PASSWORD_UNPACKED 0x24u
#define PASSWORD_WORK 0x30u
#define PASSWORD_PARITY 0x31u
#define PASSWORD_DIGIT 0x32u
#define PASSWORD_ROW 0x33u
#define PASSWORD_BIT_MASKS 0xBD24u
#define PASSWORD_GLYPHS 0xBD6Fu
#define PASSWORD_SHOWN 0xFFCBu
#define PASSWORD_INTRO_DONE 0x10u
#define FULL_ENERGY 0x40u

static uint8_t count_bits(uint8_t value) {
    uint8_t count = 0;
    for (; value != 0u; value = (uint8_t)(value >> 1)) {
        count = (uint8_t)(count + (value & 1u));
    }
    return count;
}

static uint8_t password_checksum(const MmxState *s, uint8_t bytes) {
    uint8_t mixed = (uint8_t)(mmx_dp_r8(s, bytes) ^ mmx_dp_r8(s, (uint8_t)(bytes + 1u)) ^
        mmx_dp_r8(s, (uint8_t)(bytes + 2u)) ^ mmx_dp_r8(s, (uint8_t)(bytes + 3u)));
    return (uint8_t)(((mixed >> 4) ^ mixed) & 0x0Fu);
}

static void password_scramble(MmxState *s, uint8_t bytes) {
    uint8_t key = (uint8_t)(mmx_dp_r8(s, (uint8_t)(bytes + 3u)) & 0xF0u);
    key = (uint8_t)(key | (key >> 4));
    mmx_dp_w8(s, PASSWORD_WORK, key);
    for (uint8_t i = 0; i < 3u; i++) {
        dp_flip_bits(s, (uint8_t)(bytes + i), key);
    }
}

void password_encode(MmxState *s) {
    mmx_dp_w8(s, PASSWORD_PACKED, mmx_wram_r8(s, WRAM_UPGRADE_FLAGS));
    mmx_dp_w8(s, PASSWORD_PACKED + 1u, mmx_wram_r8(s, WRAM_HEART_TANK_FLAGS));
    uint8_t weapons = 0;
    for (int weapon = 7; weapon >= 0; weapon--) {
        uint8_t energy = mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + 2u * (uint32_t)weapon);
        weapons = (uint8_t)((weapons << 1) | ((energy >> 6) & 1u));
    }
    mmx_dp_w8(s, PASSWORD_PACKED + 2u, weapons);

    uint8_t flags = (uint8_t)(mmx_wram_r8(s, WRAM_CAPSULE_VISIT_COUNT) >> 7);
    prng_next(s);
    flags = (uint8_t)(flags | (get_a8(s) & 0xE0u));
    if (mmx_wram_r8(s, WRAM_INTRO_STAGE_DONE) != 0u) {
        flags = (uint8_t)(flags | PASSWORD_INTRO_DONE);
    }
    for (uint8_t i = 0; i < 3u; i++) {
        uint8_t parity = (uint8_t)(count_bits(mmx_dp_r8(s, (uint8_t)(PASSWORD_PACKED + i))) & 1u);
        flags = (uint8_t)(flags | (parity << (3u - i)));
    }
    mmx_dp_w8(s, PASSWORD_PACKED + 3u, flags);
    mmx_dp_w8(s, PASSWORD_PACKED + 4u, password_checksum(s, PASSWORD_PACKED));
    password_scramble(s, PASSWORD_PACKED);

    for (int digit = PASSWORD_DIGITS - 1; digit >= 0; digit--) {
        uint8_t code = 0;
        for (uint8_t i = 0; i < 5u; i++) {
            uint8_t mask = enemy_data_r8(s, (uint16_t)(PASSWORD_BIT_MASKS + i * PASSWORD_DIGITS + (uint32_t)digit));
            if (mask != 0u) {
                bool set = (mmx_dp_r8(s, (uint8_t)(PASSWORD_PACKED + i)) & mask) == mask;
                code = (uint8_t)((code << 1) | (set ? 1u : 0u));
            }
        }
        mmx_dp_w8(s, PASSWORD_WORK, code);
        mmx_dp_w8(s, (uint8_t)(PASSWORD_CODES + digit), code);
        mmx_wram_w8(s, PASSWORD_SHOWN + (uint32_t)digit, enemy_data_r8(s, (uint16_t)(PASSWORD_GLYPHS + digit * 8 + code)));
    }
}

void password_unpack_digit(MmxState *s) {
    uint8_t byte = (uint8_t)(s->y & 0xFFu);
    uint8_t mask;
    for (;;) {
        uint8_t row = (uint8_t)(byte << 2);
        mmx_dp_w8(s, PASSWORD_ROW, row);
        uint8_t entry = (uint8_t)(row * 3u + mmx_dp_r8(s, PASSWORD_DIGIT));
        mask = enemy_data_r8(s, (uint16_t)(PASSWORD_BIT_MASKS + entry));
        if (mask != 0u) {
            break;
        }
        byte++;
    }
    uint8_t bits = mmx_dp_r8(s, PASSWORD_WORK);
    mmx_dp_w8(s, PASSWORD_WORK, (uint8_t)(bits << 1));
    if (bits & 0x80u) {
        dp_set_bits(s, (uint8_t)(PASSWORD_UNPACKED + byte), mask);
    }
    s->y = (uint8_t)(byte + 1u);
}

void password_parity_check(MmxState *s) {
    uint8_t ones = count_bits(mmx_dp_r8(s, PASSWORD_WORK));
    s->x = ones;
    set_a8(s, (uint8_t)((ones ^ mmx_dp_r8(s, PASSWORD_PARITY)) & 1u));
    s->z = get_a8(s) == 0u;
    s->n = false;
}

static bool password_byte_parity_ok(MmxState *s, uint8_t byte) {
    mmx_dp_w8(s, PASSWORD_WORK, mmx_dp_r8(s, (uint8_t)(PASSWORD_UNPACKED + byte)));
    mmx_dp_w8(s, PASSWORD_PARITY, (uint8_t)((mmx_dp_r8(s, PASSWORD_UNPACKED + 3u) >> (3u - byte)) & 1u));
    password_parity_check(s);
    return s->z;
}

static bool password_is_valid(MmxState *s) {
    bool intro_done = (mmx_dp_r8(s, PASSWORD_UNPACKED + 3u) & PASSWORD_INTRO_DONE) != 0u;
    bool has_items = (mmx_dp_r8(s, PASSWORD_UNPACKED) | mmx_dp_r8(s, PASSWORD_UNPACKED + 1u) | mmx_dp_r8(s, PASSWORD_UNPACKED + 2u)) != 0u;
    if (!intro_done && has_items) {
        return false;
    }
    uint8_t mixed = (uint8_t)(mmx_dp_r8(s, PASSWORD_UNPACKED) ^ mmx_dp_r8(s, PASSWORD_UNPACKED + 1u) ^
        mmx_dp_r8(s, PASSWORD_UNPACKED + 2u) ^ mmx_dp_r8(s, PASSWORD_UNPACKED + 3u));
    mmx_dp_w8(s, PASSWORD_WORK, mixed);
    if (password_checksum(s, PASSWORD_UNPACKED) != mmx_dp_r8(s, PASSWORD_UNPACKED + 4u)) {
        return false;
    }
    return password_byte_parity_ok(s, 0u) && password_byte_parity_ok(s, 1u) && password_byte_parity_ok(s, 2u);
}

static void password_load_progress(MmxState *s) {
    uint8_t upgrades = mmx_dp_r8(s, PASSWORD_UNPACKED);
    uint8_t hearts = mmx_dp_r8(s, PASSWORD_UNPACKED + 1u);
    uint8_t weapons = mmx_dp_r8(s, PASSWORD_UNPACKED + 2u);
    uint8_t flags = mmx_dp_r8(s, PASSWORD_UNPACKED + 3u);

    mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, upgrades);
    uint8_t tanks = count_bits((uint8_t)(upgrades & 0xF0u));
    for (uint8_t i = 0; i < 4u; i++) {
        mmx_wram_w8(s, WRAM_SUB_TANKS + i, i < tanks ? 0x80u : 0x00u);
    }
    mmx_wram_w8(s, WRAM_HEART_TANK_FLAGS, hearts);
    mmx_wram_w8(s, WRAM_MAX_HEALTH, (uint8_t)(count_bits(hearts) * 2u + 0x10u));
    mmx_wram_w8(s, WRAM_STORY_FLAGS, weapons == 0xFFu ? 0x40u : 0x00u);
    for (uint32_t weapon = 0; weapon < 8u; weapon++) {
        mmx_wram_w8(s, WRAM_WEAPON_ENERGY + 1u + 2u * weapon, (weapons >> weapon) & 1u ? FULL_ENERGY : 0x00u);
    }
    mmx_dp_w8(s, PASSWORD_WORK, 0x00u);
    mmx_wram_w8(s, WRAM_WEAPON_ENERGY + 0x11u, FULL_ENERGY);
    if (flags & 0x01u) {
        mmx_wram_w8(s, WRAM_CAPSULE_VISIT_COUNT, 0x80u);
    }
    mmx_wram_w8(s, WRAM_INTRO_STAGE_DONE, (uint8_t)(flags & PASSWORD_INTRO_DONE));
    mmx_wram_w8(s, WRAM_LIVES, 0x02u);
    mmx_wram_w8(s, WRAM_SIGMA_PROGRESS, 0x00u);
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x00u);
    if ((mmx_wram_r16(s, WRAM_PAD1_HELD) & 0x0470u) != 0x0470u) {
        mmx_wram_w8(s, WRAM_CAPSULE_VISIT_COUNT, 0x00u);
    }
}

void password_decode(MmxState *s) {
    for (uint8_t i = 0; i < 6u; i++) {
        mmx_dp_w8(s, (uint8_t)(PASSWORD_UNPACKED + i), 0x00u);
    }
    for (int digit = PASSWORD_DIGITS - 1; digit >= 0; digit--) {
        mmx_dp_w8(s, PASSWORD_DIGIT, (uint8_t)digit);
        mmx_dp_w8(s, PASSWORD_WORK, (uint8_t)(mmx_dp_r8(s, (uint8_t)(PASSWORD_CODES + digit)) << 5));
        s->y = 0u;
        for (uint8_t bit = 0; bit < 3u; bit++) {
            password_unpack_digit(s);
        }
    }
    mmx_dp_w8(s, PASSWORD_DIGIT, 0xFFu);
    password_scramble(s, PASSWORD_UNPACKED);

    s->n = false;
    if (!password_is_valid(s)) {
        set_a8(s, 0x74u);
        apu_queue_sound_long(s);
        s->z = false;
        return;
    }
    password_load_progress(s);
    set_a8(s, 0x00u);
    s->z = true;
}

void password_digits_to_codes(MmxState *s) {
    for (int digit = PASSWORD_DIGITS - 1; digit >= 0; digit--) {
        uint16_t glyphs = (uint16_t)(PASSWORD_GLYPHS + digit * 8);
        mmx_dp_w16(s, PASSWORD_WORK, glyphs);
        uint8_t typed = mmx_dp_r8(s, (uint8_t)(PASSWORD_TYPED + digit));
        uint8_t code = 7u;
        while (enemy_data_r8(s, (uint16_t)(glyphs + code)) != typed) {
            code--;
        }
        mmx_dp_w8(s, (uint8_t)(PASSWORD_CODES + digit), code);
    }
}
