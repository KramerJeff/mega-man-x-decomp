#include "mmx_routines.h"

void enemy_spawn_enemy_3c_long(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0xFFu));
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x3Cu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_wram_r8(s, WRAM_SCRATCH));
    }
}

void enemy_69_table_7fd000_clear(MmxState *s) {
    for (uint32_t i = 0u; i < 0xE0u; i += 2u) {
        mmx_wram_w16(s, 0x1D000u + i, 0x0000u);
    }
}

void enemy_69_spread_from_middle(MmxState *s) {
    for (uint32_t i = 0u; i <= 0x6Fu; i++) {
        mmx_wram_w8(s, 0x1D000u + i, mmx_wram_r8(s, 0x1D001u + i));
    }
    for (uint32_t i = 0u; i <= 0x6Eu; i++) {
        mmx_wram_w8(s, 0x1D0DFu - i, mmx_wram_r8(s, 0x1D0DEu - i));
    }
    mmx_wram_w8(s, 0x1D070u, (uint8_t)(mmx_dp_r8(s, 0x3Bu) | 0xE0u));
}

void enemy_69_init_spread_table(MmxState *s) {
    for (uint32_t i = 0u; i <= 0x6Cu; i++) {
        mmx_wram_w8(s, 0x1D000u + i, mmx_wram_r8(s, 0x1D008u + i));
    }
    for (uint32_t i = 0u; i <= 0x6Cu; i++) {
        mmx_wram_w8(s, 0x1D0DFu - i, mmx_wram_r8(s, 0x1D0D5u - i));
    }
    uint8_t v = (uint8_t)(mmx_dp_r8(s, 0x3Bu) | 0xE0u);
    for (uint32_t i = 0x6Cu; i <= 0x73u; i++) {
        mmx_wram_w8(s, 0x1D000u + i, v);
    }
}

void enemy_69_spawn_shot_2e(MmxState *s) {
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x10u);
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, 0x37u) << 1) & 0xFFu);
    uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xD834u + idx));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, vx);
    uint16_t vy = (uint16_t)(0u - mmx_rom_r16(s, 0x06u, (uint16_t)(0xD838u + idx)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, vy);
    enemy_shot_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x0Au, 0x2Eu);
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Du));
        mmx_wram_w16(s, slot + 0x1Au, vx);
        mmx_wram_w16(s, slot + 0x1Cu, vy);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
        mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    }
}

void enemy_69_spawn_obj_1928_31(MmxState *s) {
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x31u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0014u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_69_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x08u);
    mmx_dp_w8(s, 0x27u, 0x20u);
    s->a = 0x00u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD820u);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, 0x0064u);
    mmx_wram_w8(s, WRAM_CHECKPOINT, 0x01u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    if (mmx_wram_r8(s, 0x1F7Du) == 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x2Eu);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_69_intro_setup(MmxState *s) {
    uint16_t t = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x3Cu);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x1Au);
        obj_1928_type_2a_spawn_long(s);
        s->a = 0x09u;
        enemy_spawn_enemy_3c_long(s);
    } else {
        mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, (uint16_t)(t - 1u));
    }
    object_update_visibility(s);
}

void enemy_69_intro_hold_player(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            player_set_sub_state_3e(s);
            mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x50u);
        } else {
            mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
        }
    }
    object_update_visibility(s);
}

void enemy_69_intro_dialog(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
        if (t == 0u) {
            mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
            mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
            mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
            mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x1Bu);
            obj_1928_type_2a_spawn_long(s);
            s->a = 0x09u;
            enemy_spawn_enemy_3c_long(s);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        }
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u));
    }
    object_update_visibility(s);
}

void enemy_69_intro_show(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_wram_w8(s, 0x1F7Du, 0x02u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x00u);
    }
    object_update_visibility(s);
}

void enemy_69_intro_wait_script(MmxState *s) {
    if (mmx_wram_r16(s, 0x1E60u) == mmx_wram_r16(s, 0x1E5Eu)) {
        if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) == 0u) {
            player_set_sub_state_1e(s);
            mmx_wram_w8(s, 0x1F49u, 0x01u);
        }
        uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
        if (t != 0u) {
            mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
        } else {
            mmx_wram_w16(s, 0x1F0Eu, s->dp);
            mmx_dp_w8(s, 0x27u, 0x00u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        }
    }
    object_update_visibility(s);
}

void enemy_69_intro_fill_bar(MmxState *s) {
    mmx_wram_w8(s, 0x1F49u, 0x00u);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
        if (hp != 0x20u) {
            mmx_dp_w8(s, 0x27u, (uint8_t)((hp + 1u) | 0x80u));
            s->a = 0x0Cu;
            apu_queue_sound_long(s);
        } else if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
            s->a = 0x00u;
            object_anim_start(s);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
            mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x10u);
            if (mmx_wram_r8(s, 0x1F26u) != 0u) {
                s->a = 0x24u;
                apu_play_song_long(s);
            }
        }
    }
    object_update_visibility(s);
}

void enemy_69_intro_start_fight(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x38u, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        player_clear_sub_state(s);
    } else {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_69_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_69_intro_setup(s); break;
        case 0x02u: enemy_69_intro_hold_player(s); break;
        case 0x04u: enemy_69_intro_dialog(s); break;
        case 0x06u: enemy_69_intro_show(s); break;
        case 0x08u: enemy_69_intro_wait_script(s); break;
        case 0x0Au: enemy_69_intro_fill_bar(s); break;
        case 0x0Cu: enemy_69_intro_start_fight(s); break;
        default: break;
    }
}

void enemy_69_jump_shot_init(MmxState *s) {
    s->a = 0x02u;
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0600u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t off = (px >= ox) ? 0x0040u : 0xFFC0u;
    mmx_wram_w16(s, WRAM_SCRATCH, off);
    uint16_t vx = (uint16_t)(((uint16_t)(px + off - ox)) << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    object_apply_accel_down(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x35u, 0x00u);
}

void enemy_69_jump_shot_windup(MmxState *s) {
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u && (af & 0x01u) == 0u) {
        if (mmx_dp_r8(s, 0x38u) != 0u) {
            if ((af & 0x02u) != 0x02u) {
                s->a = 0x07u;
                object_anim_start(s);
            }
        } else {
            s->a = 0x03u;
            object_anim_start(s);
        }
    }
    object_apply_accel_down(s);
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
        if ((vy & 0x8000u) != 0u) {
            if (mmx_dp_r8(s, 0x38u) != 0u) {
                mmx_dp_w8(s, 0x03u, 0x04u);
                s->a = (uint16_t)((vy & 0xFF00u) | 0x09u);
                object_anim_start(s);
                mmx_dp_w8(s, 0x37u, 0x01u);
                enemy_69_spawn_shot_2e(s);
                mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u));
                return;
            }
            mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u));
        }
    }
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) != 0u) {
        s->a = 0x04u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x1Eu);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        if (mmx_dp_r8(s, 0x35u) == 0u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
    object_anim_advance(s);
}

void enemy_69_jump_shot_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        if ((mmx_dp_r8(s, 0x37u) & 0x80u) == 0u) {
            s->a = 0x09u;
            object_anim_start(s);
            enemy_69_spawn_shot_2e(s);
            mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u));
        } else {
            mmx_dp_w8(s, 0x03u, 0x0Au);
            s->a = 0x08u;
            object_anim_start(s);
            return;
        }
    }
    object_anim_advance(s);
}

void enemy_69_jump_shot_air(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->a = 0x04u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x0Au);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    object_anim_advance(s);
}

void enemy_69_jump_shot_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x01u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x0Cu);
    } else {
        object_anim_advance(s);
    }
}

void enemy_69_jump_shot_recover(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = 0x05u;
        object_anim_start(s);
    } else {
        object_anim_advance(s);
    }
}

void enemy_69_jump_shot_end(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        s->a = 0x00u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x1Eu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    } else {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
        object_anim_advance(s);
    }
}

void enemy_69_sub_jump_shot_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_69_jump_shot_init(s); break;
        case 0x02u: enemy_69_jump_shot_windup(s); break;
        case 0x04u: enemy_69_jump_shot_fire(s); break;
        case 0x06u: enemy_69_jump_shot_air(s); break;
        case 0x08u: enemy_69_jump_shot_land(s); break;
        case 0x0Au: enemy_69_jump_shot_recover(s); break;
        case 0x0Cu: enemy_69_jump_shot_end(s); break;
        default: break;
    }
}

void enemy_69_aim_shot_init(MmxState *s) {
    s->a = 0x01u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_angle_to_player(s);
    uint8_t idx = (uint8_t)((s->a << 2) & 0xFFu);
    uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx));
    vx = ((vx & 0x8000u) != 0u) ? (uint16_t)((vx << 1) | 0xF000u) : (uint16_t)(vx << 1);
    mmx_dp_w16(s, 0x3Cu, vx);
    uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx));
    vy = ((vy & 0x8000u) != 0u) ? (uint16_t)((vy << 1) | 0xF000u) : (uint16_t)(vy << 1);
    mmx_dp_w16(s, 0x3Eu, vy);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x01u);
}

void enemy_69_aim_shot_wait(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    } else {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    }
}

void enemy_69_aim_shot_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        enemy_shot_table_find_free(s);
        if ((s->a & 0xFFu) == 0u) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot + 0x0Au, 0x2Fu);
            mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
            uint16_t dx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0018u : 0xFFE8u;
            mmx_wram_w16(s, WRAM_SCRATCH, dx);
            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0007u));
            mmx_wram_w16(s, slot + 0x1Au, mmx_dp_r16(s, 0x3Cu));
            mmx_wram_w16(s, slot + 0x1Cu, mmx_dp_r16(s, 0x3Eu));
            mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
            mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
            mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
            mmx_dp_w8(s, 0x03u, 0x06u);
        }
    }
    object_anim_advance(s);
}

void enemy_69_aim_shot_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x1Eu);
        s->a = 0x00u;
        object_anim_start(s);
    } else {
        object_anim_advance(s);
    }
}

void enemy_69_sub_aim_shot_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_69_aim_shot_init(s); break;
        case 0x02u: enemy_69_aim_shot_wait(s); break;
        case 0x04u: enemy_69_aim_shot_fire(s); break;
        case 0x06u: enemy_69_aim_shot_end(s); break;
        default: break;
    }
}

void enemy_69_dash_init(MmxState *s) {
    s->a = 0x06u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD82Au);
    uint16_t off;
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
        off = 0x0034u;
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
        off = 0xFFCCu;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, off);
    mmx_dp_w16(s, 0x3Cu, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + off));
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x03u);
}

void enemy_69_dash_windup(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x10u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    } else {
        object_anim_advance(s);
    }
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) == 0u) {
        enemy_69_spawn_obj_1928_31(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x03u);
    }
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u));
    object_apply_speed_x(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t tx = mmx_dp_r16(s, 0x3Cu);
    uint16_t diff = (uint16_t)(ox - tx);
    if (ox < tx) {
        diff = (uint16_t)(0u - diff);
    }
    if (((uint16_t)(diff - 0x0010u) & 0x8000u) != 0u) {
        s->a = (uint16_t)(diff & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_69_dash_move(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) == 0u) {
        enemy_69_spawn_obj_1928_31(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x03u);
    }
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u));
    object_apply_speed_x(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t tx = mmx_dp_r16(s, 0x3Cu);
    uint16_t diff = (uint16_t)(ox - tx);
    if (ox < tx) {
        diff = (uint16_t)(0u - diff);
    }
    if (((uint16_t)(diff - 0x000Au) & 0x8000u) != 0u) {
        s->a = (uint16_t)(diff & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x28u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    } else {
        object_anim_advance(s);
    }
}

void enemy_69_sub_dash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_69_dash_init(s); break;
        case 0x02u: enemy_69_dash_windup(s); break;
        case 0x04u: enemy_69_dash_move(s); break;
        default: break;
    }
}

void enemy_69_sub_face_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xD820u);
    object_face_player_bank_07(s);
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t != 0u) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
        object_anim_advance(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) != 0u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        object_anim_advance(s);
        return;
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t diff = (uint16_t)(px - ox);
    if (px >= ox) {
        diff = (uint16_t)(0u - diff);
    }
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x07u);
    if (((uint16_t)(diff - 0x0050u) & 0x8000u) != 0u) {
        if (r == 0u) {
            mmx_dp_w8(s, 0x38u, 0x01u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        } else if (r == 1u) {
            mmx_dp_w8(s, 0x38u, 0x00u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        } else if (r < 5u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        } else {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        }
    } else if (((uint16_t)(diff - 0x00A0u) & 0x8000u) != 0u) {
        if (r == 0u) {
            mmx_dp_w8(s, 0x38u, 0x00u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        } else if (r < 4u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        } else if (r < 6u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        } else {
            mmx_dp_w8(s, 0x38u, 0x01u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    } else {
        if (r < 2u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        } else if (r < 4u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        } else {
            mmx_dp_w8(s, 0x38u, 0x01u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    }
    mmx_dp_w8(s, 0x03u, 0x00u);
    object_anim_advance(s);
}

void enemy_69_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_69_sub_jump_shot_dispatch(s); break;
        case 0x02u: enemy_69_sub_aim_shot_dispatch(s); break;
        case 0x04u: enemy_69_sub_face_player(s); break;
        case 0x06u: enemy_69_sub_dash_dispatch(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x27u) != 0u) {
        uint8_t inv = mmx_dp_r8(s, 0x3Au);
        if (inv == 0u) {
            mmx_dp_w8(s, 0x28u, 0x03u);
        } else {
            mmx_dp_w8(s, 0x3Au, (uint8_t)(inv - 1u));
        }
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
                    s->a = 0x13u;
                    apu_queue_sound_at_object_long(s);
                    mmx_dp_w8(s, OBJ_STATE, 0x06u);
                    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                    mmx_dp_w8(s, 0x03u, 0x00u);
                    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
                    mmx_wram_w8(s, 0x1F0Cu, 0x01u);
                    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x14u);
                    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
                    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
                    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
                    player_freeze(s);
                    object_update_visibility(s);
                    return;
                }
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
            }
            s->a = 0x13u;
            apu_queue_sound_at_object_long(s);
            mmx_dp_w8(s, 0x3Au, 0x18u);
            mmx_dp_w8(s, 0x28u, 0x05u);
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
        }
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
}

void enemy_69_defeat_hold_shots(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t != 0u) {
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    } else {
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x00u);
        s->y = 0x02u;
        s->a = 0xF6u;
        apu_queue_command_long(s);
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_wram_w8(s, 0x0BB9u, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) | 0x30u));
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x78u);
        s->a = 0x0Cu;
        object_anim_start(s);
    }
    object_update_visibility(s);
}

void enemy_69_defeat_wait(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0xFFu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    } else {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_69_defeat_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        s->a = 0x20u;
        camera_shake_y_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x002Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x002Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    object_anim_advance(s);
    object_update_visibility(s);
    object_spawn_effect_random(s);
}

void enemy_69_defeat_clear_table(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    for (uint16_t i = 0u; i <= 0x06u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD848u + i)));
    }
    for (uint16_t i = 0u; i <= 0x09u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD84Fu + i)));
    }
    enemy_69_table_7fd000_clear(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x01u);
    enemy_69_spread_from_middle(s);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0xC0u);
    object_update_visibility(s);
}

void enemy_69_defeat_explode(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        uint8_t c = mmx_dp_r8(s, 0x3Bu);
        if (c != 0x1Fu) {
            mmx_dp_w8(s, 0x3Bu, (uint8_t)(c + 1u));
        }
    }
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) == 0xB0u) {
        s->a = 0x21u;
        apu_queue_sound_long(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        return;
    }
    if (t >= 0xB0u) {
        enemy_69_spread_from_middle(s);
    } else {
        enemy_69_init_spread_table(s);
    }
    object_update_visibility(s);
}

void enemy_69_defeat_fade(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u));
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) - 1u));
        uint8_t b = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) - 1u);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, b);
        if (b == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        }
    }
}

void enemy_69_defeat_finish(MmxState *s) {
    mmx_wram_w8(s, 0x1F10u, 0x04u);
    mmx_wram_w16(s, 0x1E60u, 0x0F00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
    mmx_wram_w8(s, 0x1F0Cu, 0x00u);
    player_clear_sub_state(s);
    object_delete_keep_record(s);
}

void enemy_69_state_defeat_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_69_defeat_hold_shots(s); break;
        case 0x02u: enemy_69_defeat_shake(s); break;
        case 0x04u: enemy_69_defeat_clear_table(s); break;
        case 0x06u: enemy_69_defeat_explode(s); break;
        case 0x08u: enemy_69_defeat_fade(s); break;
        case 0x0Au: enemy_69_defeat_finish(s); break;
        case 0x0Cu: enemy_69_defeat_wait(s); break;
        default: break;
    }
}

void enemy_type_69(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_69_state_init(s); break;
        case 0x02u: enemy_69_state_intro_dispatch(s); break;
        case 0x04u: enemy_69_state_active(s); break;
        case 0x06u: enemy_69_state_defeat_dispatch(s); break;
        default: break;
    }
}
