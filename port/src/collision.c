#include "mmx_routines.h"

static uint16_t sign_extend_u8(uint8_t v) {
    return (v & 0x80u) ? (uint16_t)(0xFF00u | v) : (uint16_t)v;
}

void object_test_hitbox_overlap(MmxState *s) {
    uint16_t hb_a = mmx_dp_r16(s, OBJ_HITBOX);
    if (hb_a == 0u) {
        s->c = false;
        return;
    }
    uint16_t hb_b = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_HITBOX));
    if (hb_b == 0u) {
        s->c = false;
        return;
    }

    uint16_t bx = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_X_POS));
    uint16_t by = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_Y_POS));
    uint16_t ax = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t ay = mmx_dp_r16(s, OBJ_Y_POS);
    uint8_t b_attr = mmx_wram_r8(s, (uint32_t)(s->x + OBJ_ATTR));
    uint8_t a_attr = mmx_dp_r8(s, OBJ_ATTR);

    mmx_wram_w16(s, WRAM_SCRATCH + 4u, bx);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, by);
    mmx_wram_w16(s, WRAM_SCRATCH + 12u, ax);
    mmx_wram_w16(s, WRAM_SCRATCH + 14u, ay);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, b_attr);
    mmx_wram_w8(s, WRAM_SCRATCH + 9u, a_attr);

    uint8_t bank = s->db;
    uint16_t sum_w = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 2u)) + mmx_rom_r8(s, bank, (uint16_t)(hb_b + 2u)));
    uint16_t sum_h = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 3u)) + mmx_rom_r8(s, bank, (uint16_t)(hb_b + 3u)));
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, sum_w);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, sum_h);

    uint16_t off_bx = sign_extend_u8(mmx_rom_r8(s, bank, hb_b));
    if (b_attr & 0x40u) {
        off_bx = (uint16_t)(0u - off_bx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, off_bx);
    mmx_wram_w16(s, 0x0010u, 0u);

    uint16_t off_ax = sign_extend_u8(mmx_rom_r8(s, bank, hb_a));
    if (a_attr & 0x40u) {
        off_ax = (uint16_t)(0u - off_ax);
    }
    uint16_t dx = (uint16_t)(off_ax + ax - bx - off_bx);
    uint16_t sign_flag = 0u;
    if (dx & 0x8000u) {
        sign_flag = 0xFFFFu;
        mmx_wram_w16(s, 0x0010u, sign_flag);
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, dx);

    bool overlap_x = (sum_w >= dx);
    uint16_t pen_x = (uint16_t)(sum_w - dx + 1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, pen_x);
    if (!(sign_flag & 0x0080u)) {
        pen_x = (uint16_t)(0u - pen_x);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, pen_x);
    s->a = pen_x;
    if (!overlap_x) {
        s->c = false;
        s->m8 = true;
        return;
    }

    uint16_t off_by = sign_extend_u8(mmx_rom_r8(s, bank, (uint16_t)(hb_b + 1u)));
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, off_by);
    mmx_wram_w16(s, 0x0010u, 0u);

    uint16_t off_ay = sign_extend_u8(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 1u)));
    uint16_t dy = (uint16_t)(off_ay + ay - by - off_by);
    sign_flag = 0u;
    if (dy & 0x8000u) {
        sign_flag = 0xFFFFu;
        mmx_wram_w16(s, 0x0010u, sign_flag);
        dy = (uint16_t)(0u - dy);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, dy);

    bool overlap_y = (sum_h >= dy);
    uint16_t pen_y = (uint16_t)(sum_h - dy + 1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, pen_y);
    if (!(sign_flag & 0x0080u)) {
        pen_y = (uint16_t)(0u - pen_y);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, pen_y);
    s->a = pen_y;
    s->c = overlap_y;
    s->m8 = true;
}

void enemy_test_other_enemies(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    mmx_dp_w8(s, 0x27u, hp);
    if (hp == 0u || mmx_dp_r8(s, 0x30u) != 0u || mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        s->m8 = true;
        s->x8 = true;
        s->z = true;
        return;
    }
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
        if (x == s->dp) {
            continue;
        }
        if (mmx_wram_r8(s, x) == 0u || mmx_wram_r8(s, (uint32_t)(x + 0x30u)) != 0u) {
            continue;
        }
        s->x = x;
        object_test_hitbox_overlap(s);
        if (s->c) {
            s->a = (uint16_t)((s->a & 0xFF00u) | mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)));
            s->z = (s->a & 0xFFu) == 0u;
            mmx_wram_w16(s, WRAM_SCRATCH, x);
            s->x8 = true;
            return;
        }
    }
    s->a = 0x1228u;
    s->m8 = true;
    s->x8 = true;
    s->z = true;
}

void object_test_enemy_shots(MmxState *s) {
    if (mmx_dp_r8(s, 0x30u) != 0u || mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->m8 = true;
        s->x8 = true;
        return;
    }
    for (uint16_t x = 0x1428u; x < 0x1628u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, x) == 0u) {
            continue;
        }
        s->x = x;
        object_test_hitbox_overlap(s);
        if (s->c) {
            if (mmx_wram_r8(s, (uint32_t)(x + 0x28u)) != 0u) {
                mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
                mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
                mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
                mmx_wram_w16(s, (uint32_t)(x + 0x2Cu), 0u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                s->m8 = true;
                s->x8 = true;
                return;
            }
            s->n = true;
            s->m8 = true;
            s->x8 = true;
            return;
        }
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->m8 = true;
    s->x8 = true;
}

void object_hitbox_overlap_center(MmxState *s) {
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;

    uint16_t other_slot = s->x;
    object_test_hitbox_overlap(s);
    mmx_wram_w16(s, 0x0010u, other_slot);

    uint16_t hb_b = mmx_wram_r16(s, (uint32_t)(other_slot + OBJ_HITBOX));
    uint16_t hb_a = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t bank = s->db;

    uint8_t bw = mmx_rom_r8(s, bank, (uint16_t)(hb_b + 2u));
    if (bw >= mmx_wram_r8(s, WRAM_SCRATCH + 4u)) {
        uint16_t half_px = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 4u) >> 1);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, half_px);
        uint8_t raw_ox = mmx_rom_r8(s, bank, hb_a);
        if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
            raw_ox = (uint8_t)(0u - raw_ox);
        }
        uint16_t center_x = (uint16_t)(sign_extend_u8(raw_ox) + mmx_dp_r16(s, OBJ_X_POS));
        uint16_t aw = mmx_rom_r8(s, bank, (uint16_t)(hb_a + 2u));
        if (!(mmx_wram_r8(s, WRAM_SCRATCH + 1u) & 0x80u)) {
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, center_x);
            mmx_wram_w16(s, WRAM_SCRATCH + 0u, (uint16_t)(center_x + aw - half_px));
        } else {
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, aw);
            mmx_wram_w16(s, WRAM_SCRATCH + 0u, (uint16_t)(center_x - aw + half_px));
        }
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_wram_r16(s, (uint32_t)(other_slot + OBJ_X_POS)));
    }

    uint8_t bh = mmx_rom_r8(s, bank, (uint16_t)(hb_b + 3u));
    if (bh >= mmx_wram_r8(s, WRAM_SCRATCH + 6u)) {
        uint16_t half_py = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 6u) >> 1);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, half_py);
        uint8_t raw_oy = mmx_rom_r8(s, bank, (uint16_t)(hb_a + 1u));
        uint16_t center_y = (uint16_t)(sign_extend_u8(raw_oy) + mmx_dp_r16(s, OBJ_Y_POS));
        uint16_t ah = mmx_rom_r8(s, bank, (uint16_t)(hb_a + 3u));
        if (!(mmx_wram_r8(s, WRAM_SCRATCH + 3u) & 0x80u)) {
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, center_y);
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(center_y + ah - half_py));
        } else {
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, ah);
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(center_y - ah + half_py));
        }
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_wram_r16(s, (uint32_t)(other_slot + OBJ_Y_POS)));
    }

    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->c = saved_c;
    s->z = saved_z;
    s->n = saved_n;
    s->v = saved_v;
}

void enemy_contact_hit_player(MmxState *s) {
    uint8_t cnt = (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_DAMAGE_COUNT) - 1u);
    if (cnt & 0x80u) {
        cnt = 0u;
    }
    mmx_wram_w8(s, WRAM_COPY_CHECK_DAMAGE_COUNT, cnt);

    uint8_t dmg = mmx_dp_r8(s, 0x26u);
    if (dmg != 0u && !(dmg & 0x80u)) {
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) + 1u));
        mmx_wram_w8(s, WRAM_PLAYER_HIT_IMMUNE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) + 1u));
        mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x0Eu);
        mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
        uint8_t amt = dmg;
        if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x04u) {
            amt = (uint8_t)((amt >> 1) + (amt & 1u));
        }
        mmx_wram_w8(s, WRAM_SCRATCH, amt);
        uint8_t hp = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) - amt);
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, hp);
        if (hp == 0u || (hp & 0x80u)) {
            mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x0Cu);
            mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
        }
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) | 0x80u));
        uint8_t facing = (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) ? 0x40u : 0x00u;
        mmx_wram_w8(s, WRAM_PLAYER_FACING, facing);
    }
    s->x8 = true;
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    s->z = false;
    s->n = false;
}

void enemy_contact_hit_ride_armor(MmxState *s) {
    uint8_t dmg = mmx_dp_r8(s, 0x26u);
    if (dmg & 0x80u) {
        s->n = true;
        s->x8 = true;
        return;
    }
    mmx_wram_w8(s, 0x0E48u, (uint8_t)(mmx_wram_r8(s, 0x0E48u) + 1u));
    mmx_wram_w8(s, 0x0E3Eu, 0x79u);
    uint8_t heading = (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_RIDE_ARMOR_X_POS)) ? 0x40u : 0x00u;
    mmx_wram_w8(s, WRAM_RIDE_ARMOR_HEADING, heading);
    uint8_t kb = (dmg < 0x08u) ? dmg : 0x07u;
    if (heading & 0x40u) {
        kb = (uint8_t)(0u - kb);
    }
    mmx_wram_w8(s, 0x0E57u, kb);
    uint8_t hp = (uint8_t)((mmx_wram_r8(s, 0x0E3Fu) & 0x7Fu) - dmg);
    if (hp & 0x80u) {
        hp = 0u;
    }
    mmx_wram_w8(s, 0x0E3Fu, (uint8_t)(hp | 0x80u));
    s->x8 = true;
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    s->z = false;
    s->n = false;
}

void enemy_contact_damage(MmxState *s) {
    if (mmx_dp_r8(s, 0x27u) == 0u) {
        s->m8 = true;
        s->x8 = true;
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->z = true;
        s->n = false;
        return;
    }
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u && mmx_wram_r8(s, 0x1F0Cu) == 0u) {
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u && mmx_wram_r8(s, WRAM_PLAYER_CONTACT_IMMUNE) == 0u) {
            s->x = 0x0BA8u;
            object_test_hitbox_overlap(s);
            if (s->c) {
                enemy_contact_hit_player(s);
                return;
            }
        } else if (mmx_wram_r8(s, WRAM_RIDE_ARMOR_EXISTS) != 0u && mmx_wram_r8(s, 0x0E48u) == 0u) {
            s->x = 0x0E18u;
            object_test_hitbox_overlap(s);
            if (s->c) {
                enemy_contact_hit_ride_armor(s);
                return;
            }
        }
    }
    s->x8 = true;
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
    s->n = false;
}

void enemy_shot_hit_deflect(MmxState *s) {
    uint16_t shot = mmx_wram_r16(s, WRAM_SCRATCH);
    mmx_wram_w8(s, (uint32_t)(shot + OBJ_STATE), 0x04u);
    mmx_wram_w8(s, (uint32_t)(shot + OBJ_SUB_STATE), 0x00u);
    if (mmx_wram_r8(s, (uint32_t)(shot + OBJ_TYPE)) != 0x1Du) {
        mmx_wram_w8(s, (uint32_t)(shot + 0x30u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(shot + 0x30u)) + 1u));
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x00u);
    mmx_wram_w8(s, WRAM_SCRATCH + 5u, (uint8_t)(mmx_wram_r8(s, WRAM_SCRATCH + 5u) + 1u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
    apu_queue_sound_at_object_long(s);
}

void enemy_shot_hit_absorb(MmxState *s) {
    uint16_t shot = mmx_wram_r16(s, WRAM_SCRATCH);
    mmx_wram_w8(s, (uint32_t)(shot + OBJ_STATE), 0x08u);
}

void enemy_take_shot_hit(MmxState *s) {
    uint16_t shot = s->x;
    mmx_wram_w16(s, 0x1F1Eu, shot);
    uint16_t shot_type = mmx_wram_r8(s, (uint32_t)(shot + OBJ_TYPE));
    mmx_wram_w16(s, WRAM_SCRATCH, shot_type);

    uint16_t tbl_idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x28u) << 1);
    uint16_t entry = (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEF37u + tbl_idx)) + shot_type);
    mmx_wram_w8(s, WRAM_SCRATCH + 5u, 0x00u);
    mmx_wram_w8(s, 0x1F1Du, (uint8_t)shot_type);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x01u);

    uint8_t dmg = mmx_rom_r8(s, s->db, (uint16_t)(0xEF37u + entry));
    if (dmg & 0x80u) {
        mmx_wram_w16(s, WRAM_SCRATCH, shot);
        if ((dmg & 0x7Fu) == 0u) {
            enemy_shot_hit_deflect(s);
        } else {
            enemy_shot_hit_absorb(s);
        }
    } else {
        if (dmg == 0u) {
            mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x00u);
        }
        if (shot_type == 0x19u || shot_type == 0x1Au) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Cu);
            apu_queue_sound_at_object_long(s);
        }
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) - dmg);
        if (hp == 0u || (hp & 0x80u)) {
            mmx_dp_w8(s, 0x27u, 0x00u);
            mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0xFFu);
            mmx_wram_w8(s, (uint32_t)(shot + OBJ_STATE), 0x06u);
        } else {
            mmx_dp_w8(s, 0x27u, hp);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x11u);
            apu_queue_sound_at_object_long(s);
            mmx_wram_w8(s, (uint32_t)(shot + OBJ_STATE), 0x08u);
            mmx_wram_w8(s, (uint32_t)(shot + OBJ_SUB_STATE), 0x00u);
            mmx_wram_w8(s, (uint32_t)(shot + 0x03u), 0x00u);
            if (mmx_wram_r8(s, (uint32_t)(shot + OBJ_TYPE)) != 0x1Du) {
                mmx_wram_w8(s, (uint32_t)(shot + 0x30u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(shot + 0x30u)) + 1u));
            }
        }
        mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
    }

    uint16_t shot_xspd = mmx_wram_r16(s, (uint32_t)(shot + OBJ_X_SPEED));
    uint8_t dir = 0x00u;
    if (shot_xspd != 0u) {
        if (shot_xspd & 0x8000u) {
            dir = 0x40u;
        }
    } else if (mmx_wram_r16(s, (uint32_t)(shot + OBJ_X_POS)) >= mmx_dp_r16(s, OBJ_X_POS)) {
        dir = 0x40u;
    }
    mmx_wram_w8(s, 0x1F1Bu, dir);

    uint8_t ret_a = mmx_wram_r8(s, WRAM_SCRATCH + 4u);
    uint8_t ret_v = mmx_wram_r8(s, WRAM_SCRATCH + 5u);
    s->x = shot;
    object_hitbox_overlap_center(s);
    mmx_wram_w16(s, (uint32_t)(shot + 0x33u), mmx_wram_r16(s, WRAM_SCRATCH + 0u));
    mmx_wram_w16(s, (uint32_t)(shot + 0x35u), mmx_wram_r16(s, WRAM_SCRATCH + 2u));

    s->m8 = true;
    s->x8 = true;
    s->v = (ret_v != 0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | ret_a);
    s->z = (ret_a == 0u);
    s->n = ((ret_a & 0x80u) != 0u);
}

void enemy_test_player_shots(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    mmx_dp_w8(s, 0x27u, hp);
    if (hp == 0u || mmx_dp_r8(s, 0x30u) != 0u || mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        s->m8 = true;
        s->x8 = true;
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->z = true;
        s->n = false;
        return;
    }
    for (uint16_t x = 0x1228u; x < 0x1428u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, (uint32_t)(x + OBJ_ACTIVE)) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint32_t)(x + 0x30u)) != 0u) {
            continue;
        }
        s->x = x;
        object_test_hitbox_overlap(s);
        if (s->c) {
            enemy_take_shot_hit(s);
            return;
        }
    }
    s->m8 = true;
    s->x8 = true;
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
    s->n = false;
}

void object_take_hit_from_fired_shot(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;

    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t shot = s->x;
        uint8_t stype = (uint8_t)(mmx_wram_r8(s, WRAM_SHOT_FIRED_TYPE) - 1u);
        mmx_wram_w8(s, (uint32_t)(shot + OBJ_TYPE), stype);
        if (stype == 0x08u) {
            mmx_wram_w8(s, 0x0C20u, (uint8_t)(mmx_wram_r8(s, 0x0C20u) - 1u));
        }
        mmx_wram_w16(s, (uint32_t)(shot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(shot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)(shot + OBJ_HITBOX), mmx_dp_r16(s, OBJ_HITBOX));
        mmx_wram_w8(s, (uint32_t)(shot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
        s->x = shot;
        enemy_take_shot_hit(s);
        mmx_wram_w8(s, (uint32_t)(shot + OBJ_STATE), 0x00u);
        s->dp = shot;
        shot_spawn_hit_effect(s);
    }

    s->dp = saved_dp;
    s->x = saved_x;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->c = saved_c;
    s->z = saved_z;
    s->n = saved_n;
    s->v = saved_v;
}

void object_solid_push_player(MmxState *s) {
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;

    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_wram_r16(s, 0x0BCAu));
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx);
            uint16_t ov_y = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
            if (ov_y >= 0x0008u) {
                uint16_t flag = 0x0002u;
                uint16_t ov_x = mmx_wram_r16(s, WRAM_SCRATCH + 4u);
                if (ov_x >= 0x0008u) {
                    ov_x = 0x0007u;
                }
                uint16_t push = (uint16_t)(ov_x - 1u);
                if ((mmx_wram_r16(s, WRAM_SCRATCH) & 0x8000u) != 0u) {
                    flag = 0x0001u;
                    push = (uint16_t)(0u - push);
                }
                mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(push + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
                mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | flag));
            } else {
                uint16_t flag = 0x0008u;
                uint16_t push;
                if ((mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x8000u) != 0u) {
                    mmx_dp_w16(s, 0x2Cu, (uint16_t)(mmx_dp_r16(s, 0x2Cu) | 0x0001u));
                    flag = 0x0004u;
                    if (ov_y >= 0x0004u) {
                        ov_y = 0x0003u;
                    }
                    push = (uint16_t)(0u - (uint16_t)(ov_y - 1u));
                } else {
                    if ((mmx_dp_r8(s, 0x2Cu) & 0x80u) == 0u && (mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
                        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x7Fu);
                        player_take_damage(s);
                    }
                    push = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
                    if (push >= 0x0004u) {
                        push = 0x0003u;
                    }
                }
                mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(push + mmx_wram_r16(s, WRAM_PLAYER_Y_POS)));
                mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | flag));
            }
        }
    }

    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->c = saved_c;
    s->z = saved_z;
    s->n = saved_n;
    s->v = saved_v;
}
