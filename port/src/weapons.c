#include "mmx_routines.h"

void player_weapon_switch(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_COUNT) != 0u) {
        return;
    }
    if (mmx_wram_r8(s, 0x1F31u) != 0u) {
        return;
    }
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x18u || sub == 0x42u) {
        return;
    }

    bool reset_to_buster = false;
    bool switched_special = false;

    if ((mmx_dp_r8(s, PLAYER_PAD) & 0x30u) == 0x30u) {
        reset_to_buster = true;
    } else {
        uint8_t newly = mmx_dp_r8(s, PLAYER_PAD + 4u);
        if (newly & 0x20u) {
            for (;;) {
                uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
                if (w == 0x00u) {
                    w = 0x10u;
                    mmx_dp_w8(s, PLAYER_WEAPON, w);
                } else if (w == 0x02u) {
                    reset_to_buster = true;
                    break;
                } else {
                    w = (uint8_t)(w - 2u);
                    mmx_dp_w8(s, PLAYER_WEAPON, w);
                }
                if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY - 1u + w) & 0x40u) {
                    switched_special = true;
                    break;
                }
            }
        } else if (newly & 0x10u) {
            for (;;) {
                uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
                if (w == 0x10u) {
                    reset_to_buster = true;
                    break;
                }
                w = (uint8_t)(w + 2u);
                mmx_dp_w8(s, PLAYER_WEAPON, w);
                if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY - 1u + w) & 0x40u) {
                    switched_special = true;
                    break;
                }
            }
        } else {
            return;
        }
    }

    if (reset_to_buster) {
        mmx_dp_w8(s, PLAYER_WEAPON, 0x00u);
        mmx_wram_w8(s, 0x1F12u, 0x04u);
    } else if (switched_special) {
        uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(0x02u | mmx_rom_r8(s, s->db, (uint16_t)(0xBAC2u + lvl))));
        mmx_wram_w8(s, 0x1F12u, 0x00u);
        s->y = (uint8_t)(mmx_dp_r8(s, PLAYER_WEAPON) + 0x3Eu);
        vram_dma_list_queue_long(s);
    }

    uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
    mmx_dp_w8(s, PLAYER_SHOT_LIMIT, mmx_rom_r8(s, s->db, (uint16_t)(0xBAB8u + (w >> 1))));
    s->x = 0x30u;
    s->y = (uint8_t)(w + 0x40u);
    palette_load_set_at(s);
    s->y = (uint16_t)(0x0100u + w);
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

void player_test_shot_blocked(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    s->z = (sub == 0x0Eu || sub == 0x16u || sub == 0x18u || sub == 0x22u ||
            sub == 0x2Eu || sub == 0x36u || sub == 0x42u);
}

void player_charge_wait_hold(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u) {
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x02u);
        mmx_dp_w8(s, PLAYER_CHARGE_TIMER, 0xB4u);
    }
}

void player_charge_level_2(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u)) {
        mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & (uint8_t)(~0x40u)));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
        apu_queue_sound_long(s);
        player_test_shot_blocked(s);
        if (!s->z) {
            if (mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u) {
                mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x04u);
            }
            uint8_t lvl = mmx_dp_r8(s, PLAYER_CHARGE_LEVEL);
            mmx_dp_w8(s, PLAYER_SHOT_LEVEL, mmx_rom_r8(s, s->db, (uint16_t)(0xBA71u + lvl)));
        }
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        player_load_weapon_palette(s);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }
    uint8_t timer = mmx_dp_r8(s, PLAYER_CHARGE_TIMER);
    if (timer == 0u) {
        return;
    }
    mmx_dp_w8(s, PLAYER_CHARGE_TIMER, (uint8_t)(timer - 1u));
    if (timer == 0x50u) {
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x02u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x02u);
        mmx_dp_w8(s, 0x82u, 0x00u);
        return;
    }
    if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) {
        if (mmx_dp_r8(s, PLAYER_CHARGE_TIMER) == 0x01u) {
            mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x01u);
            mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x01u);
            mmx_dp_w8(s, 0x82u, 0x04u);
        }
    }
}

void player_charge_level_1(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u)) {
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        player_load_weapon_palette(s);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, PLAYER_CHARGE_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_CHARGE_TIMER, timer);
    if (timer != 0x96u) {
        return;
    }
    mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x04u);
    mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) | 0x40u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x03u);
    mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x03u);
    mmx_dp_w8(s, 0x82u, 0x00u);
    player_spawn_charge_effect(s);
    player_charge_level_2(s);
}

void player_charge_update(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u || mmx_dp_r8(s, PLAYER_HEALTH) == 0u) {
        return;
    }
    bool allowed = true;
    if (!(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) && mmx_dp_r8(s, PLAYER_WEAPON) != 0u) {
        allowed = false;
    } else if (mmx_dp_r8(s, 0x7Cu) != 0u || mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        allowed = false;
    }
    if (!allowed) {
        if (mmx_dp_r8(s, 0x87u) & 0x40u) {
            mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & (uint8_t)(~0x40u)));
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
            apu_queue_sound_long(s);
        }
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }

    if (mmx_dp_r8(s, PLAYER_CHARGE_LEVEL) != 0u && mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u) {
        uint8_t ft = (uint8_t)(mmx_dp_r8(s, PLAYER_CHARGE_FLASH_TIMER) - 1u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, ft);
        if (ft == 0u) {
            mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x02u);
            uint8_t idx = mmx_dp_r8(s, 0x82u);
            uint16_t pal = mmx_rom_r16(s, s->db, (uint16_t)(0xBAD2u + idx));
            if (pal != 0u) {
                s->x = 0x0010u;
                s->y = pal;
                palette_load_set_at(s);
            } else {
                s->y = (uint16_t)(0x0100u + mmx_dp_r8(s, PLAYER_WEAPON));
                palette_load_set(s);
            }
            mmx_dp_w8(s, 0x82u, (uint8_t)(idx ^ 0x02u));
        }
    }

    if (mmx_dp_r8(s, PLAYER_SCRIPT_HOLD) != 0u) {
        return;
    }
    switch (mmx_dp_r8(s, PLAYER_CHARGE_STATE)) {
        case 0x00u:
            player_charge_wait_hold(s);
            break;
        case 0x02u:
            player_charge_level_1(s);
            break;
        case 0x04u:
            player_charge_level_2(s);
            break;
    }
}

void player_shot_play_sound(MmxState *s) {
    uint8_t sfx = 0xFFu;
    uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
    uint8_t lvl = mmx_dp_r8(s, PLAYER_SHOT_LEVEL);
    if (w == 0x00u && lvl == 0x02u) {
        sfx = 0x04u;
    } else if (w == 0x00u && lvl == 0x08u) {
        sfx = 0x02u;
    } else {
        uint8_t idx = (uint8_t)(w + ((lvl == 0x04u) ? 1u : 0u));
        sfx = mmx_rom_r8(s, s->db, (uint16_t)(0xBB0Eu + idx));
    }
    if (!(sfx & 0x80u)) {
        uint16_t saved_a = s->a;
        s->a = (uint16_t)((s->a & 0xFF00u) | sfx);
        apu_queue_sound_long(s);
        s->a = saved_a;
    }
}

void player_shot_spawn_companion(MmxState *s) {
    uint16_t slot = s->x;
    if (mmx_dp_r8(s, PLAYER_WEAPON) == 0x00u && mmx_wram_r8(s, (uint32_t)(slot + OBJ_TYPE)) == 0x02u) {
        player_shot_table_find_free(s);
        if (s->z) {
            uint16_t comp = s->x;
            mmx_wram_w8(s, (uint32_t)(comp + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(comp + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(comp + OBJ_TYPE), 0x1Du);
        }
        s->x = slot;
    }
}

void player_shot_pick_type(MmxState *s) {
    uint8_t lvl = mmx_dp_r8(s, PLAYER_SHOT_LEVEL);
    if (lvl != 0x00u && lvl != 0x01u && mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->z = true;
        return;
    }
    uint16_t slot = s->x;
    uint8_t stype = mmx_rom_r8(s, s->db, (uint16_t)(0xBA76u + (lvl >> 1)));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), stype);
    if (stype == 0x00u && mmx_dp_r8(s, PLAYER_DASH_MOMENTUM) != 0u && mmx_dp_r8(s, PLAYER_DASH_SHOT_COUNT) == 0u) {
        stype = 0x06u;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), stype);
    }
    uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
    if (w != 0x00u) {
        uint16_t energy = mmx_wram_r16(s, (uint32_t)(WRAM_WEAPON_ENERGY - 2u + w));
        if ((energy & 0x3F00u) == 0u) {
            s->z = true;
            return;
        }
        uint16_t cost = mmx_rom_r16(s, s->db, (uint16_t)(0xBA92u + w));
        uint16_t next_e = (uint16_t)((energy & 0x3FFFu) - cost);
        if (next_e & 0x8000u) {
            next_e = 0x0000u;
        }
        next_e |= 0xC000u;
        mmx_wram_w16(s, (uint32_t)(WRAM_WEAPON_ENERGY - 2u + w), next_e);
        uint16_t charge_add = 0x0000u;
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0000u);
        if (lvl == 0x04u) {
            uint16_t ccost = mmx_rom_r16(s, s->db, (uint16_t)(0xBAA4u + w));
            uint16_t ce = (uint16_t)((next_e & 0x3FFFu) - ccost);
            if (ce & 0x8000u) {
                ce = 0x0000u;
            }
            ce |= 0xC000u;
            mmx_wram_w16(s, (uint32_t)(WRAM_WEAPON_ENERGY - 2u + w), ce);
            charge_add = 0x0009u;
            mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0009u);
        }
        if (w == 0x02u) {
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x00u);
        }
        stype = (uint8_t)((w >> 1) + 0x06u + (uint8_t)charge_add);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), stype);
    }
    s->x = slot;
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_wram_r8(s, (uint32_t)(slot + OBJ_TYPE)));
    s->z = false;
}

static void player_fire_common(MmxState *s, bool keep_frame) {
    uint8_t anim_base = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, anim_base);
    if (!keep_frame) {
        if (mmx_rom_r8(s, 0x80u, 0x9E5Fu) != mmx_rom_r8(s, 0x81u, 0x8544u)) {
            mmx_wram_w8(s, WRAM_COPY_CHECK_STATE_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) | 0x80u));
        }
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_COUNT) < mmx_dp_r8(s, PLAYER_SHOT_LIMIT) &&
        mmx_wram_r8(s, WRAM_SHOT_FIRED_TYPE) == 0u &&
        (mmx_dp_r8(s, PLAYER_WEAPON) != 0x08u || mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) == 0u)) {
        player_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            player_shot_pick_type(s);
            if (!s->z) {
                uint8_t fired = (uint8_t)((s->a & 0xFFu) + 1u);
                mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, fired);
                player_shot_play_sound(s);
                if (mmx_dp_r8(s, 0x87u) & 0x40u) {
                    mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & (uint8_t)(~0x40u)));
                    s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
                    apu_queue_sound_long(s);
                }
                if (keep_frame) {
                    mmx_dp_w8(s, PLAYER_SHOT_LEVEL, 0x00u);
                }
                if (mmx_dp_r8(s, 0x3Du) == 0u) {
                    mmx_dp_w8(s, PLAYER_SHOT_COUNT, (uint8_t)(mmx_dp_r8(s, PLAYER_SHOT_COUNT) + 1u));
                    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x00u);
                    s->x = slot;
                    player_shot_spawn_companion(s);
                    if (mmx_rom_r8(s, s->db, (uint16_t)(0xBB1Fu + fired)) != 0u) {
                        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0x10u);
                        mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x00u);
                        if (keep_frame) {
                            uint8_t saved_timer = mmx_dp_r8(s, OBJ_ANIM_TIMER);
                            mmx_wram_w8(s, WRAM_SCRATCH + 1u, saved_timer);
                            uint8_t anim_idx = (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + anim_base);
                            s->a = (uint16_t)((s->a & 0xFF00u) | anim_idx);
                            object_anim_start(s);
                            uint8_t anim_idx2 = (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + mmx_wram_r8(s, WRAM_SCRATCH));
                            mmx_wram_w8(s, (uint32_t)(slot + 0x3Cu), (uint8_t)(anim_idx2 << 1));
                            mmx_dp_w8(s, OBJ_ANIM_TIMER, mmx_wram_r8(s, WRAM_SCRATCH + 1u));
                        } else {
                            mmx_wram_w8(s, (uint32_t)(slot + 0x3Cu), (uint8_t)(anim_base << 1));
                            s->a = (uint16_t)((s->a & 0xFF00u) | anim_base);
                            object_anim_start(s);
                        }
                    }
                }
            }
        }
    }
    s->x8 = true;
    mmx_dp_w8(s, PLAYER_SHOT_LEVEL, 0x00u);
}

void player_fire_keep_frame(MmxState *s) {
    player_fire_common(s, true);
}

void player_fire(MmxState *s) {
    player_fire_common(s, false);
}
