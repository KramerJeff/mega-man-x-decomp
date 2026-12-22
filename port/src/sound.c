#include "mmx_routines.h"

static void enqueue_apu_pair(MmxState *s, uint8_t cmd, uint8_t param) {
    uint8_t wr = mmx_wram_r8(s, WRAM_APU_QUEUE_WRITE);
    mmx_wram_w8(s, WRAM_APU_QUEUE + wr, cmd);
    mmx_wram_w8(s, WRAM_APU_QUEUE + 1u + wr, param);
    mmx_wram_w8(s, WRAM_APU_QUEUE_WRITE, (uint8_t)((wr + 2u) & 0x1Eu));
}

void apu_queue_command(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(s->y & 0xFFu));
    uint8_t write = mmx_wram_r8(s, WRAM_APU_QUEUE_WRITE);
    s->x = write ? write : 0x20u;
    s->a = (uint16_t)((s->a & 0xFF00u) | write);
    s->z = write == 0u;
    s->n = false;
}

void apu_queue_sound(MmxState *s) {
    s->y = 0u;
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_ff(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xFFu);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_fe(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xFEu);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_f6(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xF6u);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_stop_all(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xF0u);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_long(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(s->y & 0xFFu));
}

void apu_queue_sound_long(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), 0x00u);
}

void apu_queue_sound_at_object_long(MmxState *s) {
    int16_t diff = (int16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    int16_t pan;
    if (diff < 0) {
        pan = (int16_t)((((uint16_t)diff) >> 1) | 0x8000u);
        if (pan < (int16_t)0xFF81) {
            pan = (int16_t)0xFF81;
        }
    } else {
        pan = (int16_t)(((uint16_t)diff) >> 1);
        if (pan >= 0x007F) {
            pan = 0x007F;
        }
    }
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(pan & 0xFF));
}

#define SPC_UPLOAD_TABLE_BANK 0x09u
#define SPC_UPLOAD_TABLE 0x8000u
#define SPC_UPLOAD_BANK_BIAS 0x89u
#define SONG_RECORD_OFFSETS 0x806Bu
#define SONG_RECORDS 0x807Bu
#define SONG_RECORD_SAMPLES 0x807Cu
#define SONG_SAMPLES_END 0xFFu
#define APU_COMMAND_UPLOAD_SAMPLES 0xF9u
#define APU_COMMAND_UPLOAD_SONG 0xFAu
#define APU_COMMAND_RESTART_SONG 0xFBu
#define APU_FIRST_BLOCK_COUNTER 0xCCu

static uint8_t apu_port_read(MmxState *s, uint8_t port) {
    return s->apu->read(s->apu->ctx, port);
}

static void apu_port_write(MmxState *s, uint8_t port, uint8_t value) {
    s->apu->write(s->apu->ctx, port, value);
}

static void apu_wait_for_port(MmxState *s, uint8_t port, uint8_t value) {
    while (apu_port_read(s, port) != value) {
    }
}

static bool apu_receiver_ready(MmxState *s) {
    uint8_t low = apu_port_read(s, 0u);
    uint8_t high = apu_port_read(s, 1u);
    return low == 0xAAu && high == 0xBBu;
}

static uint8_t upload_next_byte(MmxState *s, uint16_t *offset) {
    uint8_t value = mmx_rom_r8(s, mmx_dp_r8(s, 0x12u), (uint16_t)(0x8000u + *offset));
    *offset = (uint16_t)(*offset + 1u);
    if (*offset == 0x8000u) {
        *offset = 0u;
        mmx_dp_w8(s, 0x12u, (uint8_t)(mmx_dp_r8(s, 0x12u) + 1u));
    }
    return value;
}

void apu_upload(MmxState *s) {
    uint8_t upload = (uint8_t)(s->a & 0xFFu);
    uint16_t entry = (uint16_t)(SPC_UPLOAD_TABLE + upload * 3u);
    if (s->x8) {
        mmx_dp_w8(s, 0x02u, (uint8_t)(s->y & 0xFFu));
    } else {
        mmx_dp_w16(s, 0x02u, s->y);
    }
    mmx_dp_w16(s, 0x00u, upload);
    uint16_t offset = (uint16_t)(mmx_rom_r16(s, SPC_UPLOAD_TABLE_BANK, entry) & 0x7FFFu);
    mmx_dp_w16(s, 0x10u, 0x8000u);
    mmx_dp_w8(s, 0x12u, (uint8_t)(mmx_rom_r8(s, SPC_UPLOAD_TABLE_BANK, (uint16_t)(entry + 2u)) + SPC_UPLOAD_BANK_BIAS));

    if (upload != 0u) {
        for (uint32_t i = 0; i < 0x20u; i++) {
            mmx_wram_w8(s, WRAM_APU_QUEUE + i, 0x00u);
        }
        mmx_wram_w8(s, WRAM_APU_QUEUE_WRITE, 0x00u);
        mmx_wram_w8(s, WRAM_APU_QUEUE_READ, 0x00u);
        apu_wait_for_port(s, 2u, mmx_wram_r8(s, WRAM_APU_HANDSHAKE));
        apu_port_write(s, 0u, mmx_dp_r8(s, 0x02u));
    }
    while (!apu_receiver_ready(s)) {
        if (upload != 0u) {
            apu_port_write(s, 0u, mmx_dp_r8(s, 0x02u));
        }
    }

    uint8_t counter = APU_FIRST_BLOCK_COUNTER;
    uint8_t address_high;
    for (;;) {
        uint8_t length_low = upload_next_byte(s, &offset);
        uint16_t length = (uint16_t)(length_low | (upload_next_byte(s, &offset) << 8));
        uint8_t address_low = upload_next_byte(s, &offset);
        address_high = upload_next_byte(s, &offset);
        apu_port_write(s, 3u, address_high);
        apu_port_write(s, 2u, address_low);
        apu_port_write(s, 1u, length != 0u ? 0x01u : 0x00u);
        apu_port_write(s, 0u, counter);
        apu_wait_for_port(s, 0u, counter);
        if (length == 0u) {
            break;
        }
        counter = 0u;
        for (uint16_t left = length; left != 0u; left--) {
            uint8_t value = upload_next_byte(s, &offset);
            apu_port_write(s, 0u, counter);
            apu_port_write(s, 1u, value);
            apu_wait_for_port(s, 0u, counter);
            counter++;
        }
        counter = (uint8_t)(counter + 3u);
        if (counter == 0u) {
            counter = 4u;
        }
    }
    mmx_wram_w8(s, WRAM_APU_HANDSHAKE, 0x01u);
    s->a = (uint16_t)((address_high << 8) | 0x01u);
    s->x = 0x0000u;
    s->y = (uint16_t)(offset & 0xFFu);
    s->c = true;
    s->z = false;
    s->v = false;
    s->n = false;
    s->m8 = true;
    s->x8 = true;
}

void apu_upload_song_samples(MmxState *s) {
    uint8_t record = (uint8_t)(s->y & 0xFFu);
    for (;;) {
        uint8_t samples = mmx_bus_r8(s, s->db, (uint16_t)(SONG_RECORD_SAMPLES + record));
        s->a = (uint16_t)((s->a & 0xFF00u) | samples);
        s->y = record;
        if (samples == SONG_SAMPLES_END) {
            return;
        }
        s->y = APU_COMMAND_UPLOAD_SAMPLES;
        apu_upload(s);
        record++;
    }
}

void apu_play_song(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    s->x = (uint16_t)(s->x & 0xFFu);
    uint8_t record = mmx_bus_r8(s, s->db, (uint16_t)(SONG_RECORD_OFFSETS + (s->a & 0xFFu)));
    uint8_t upload = mmx_bus_r8(s, s->db, (uint16_t)(SONG_RECORDS + record));
    s->y = record;
    if (upload != 0u) {
        apu_upload_song_samples(s);
    } else {
        upload = (uint8_t)(s->x & 0xFFu);
        uint8_t loaded = mmx_wram_r8(s, WRAM_APU_LOADED_SONG);
        if (upload == loaded) {
            s->c = true;
            s->a = (uint16_t)((s->a & 0xFF00u) | APU_COMMAND_RESTART_SONG);
            apu_queue_sound(s);
            return;
        }
    }
    mmx_wram_w8(s, WRAM_APU_LOADED_SONG, upload);
    s->a = (uint16_t)((s->a & 0xFF00u) | upload);
    s->y = APU_COMMAND_UPLOAD_SONG;
    apu_upload(s);
}

void apu_play_song_long(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->dp = 0x0000u;
    apu_play_song(s);
    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void apu_send_queued_command(MmxState *s) {
    uint8_t read = mmx_wram_r8(s, WRAM_APU_QUEUE_READ);
    uint8_t write = mmx_wram_r8(s, WRAM_APU_QUEUE_WRITE);
    s->m8 = true;
    s->x8 = true;
    s->x = read;
    s->y = (uint16_t)(s->y & 0xFFu);
    s->c = read >= write;
    s->z = read == write;
    s->n = ((read - write) & 0x80) != 0;
    if (s->z) {
        return;
    }
    uint8_t answer = apu_port_read(s, 2u);
    uint8_t handshake = mmx_wram_r8(s, WRAM_APU_HANDSHAKE);
    s->a = (uint16_t)((s->a & 0xFF00u) | answer);
    s->c = answer >= handshake;
    s->z = answer == handshake;
    s->n = ((answer - handshake) & 0x80) != 0;
    if (!s->z) {
        return;
    }
    mmx_wram_w8(s, WRAM_APU_HANDSHAKE, (uint8_t)(answer + 1u));
    uint8_t param = mmx_wram_r8(s, WRAM_APU_QUEUE + 1u + read);
    uint8_t command = mmx_wram_r8(s, WRAM_APU_QUEUE + read);
    apu_port_write(s, 1u, param);
    s->c = command >= 0xF0u;
    if (command >= 0xF0u) {
        s->c = command >= 0xFEu;
        if (command >= 0xFEu) {
            param = 0x02u;
        }
        apu_port_write(s, 2u, 0x00u);
        apu_port_write(s, 3u, param);
    }
    apu_port_write(s, 0u, command);
    s->y = param;
    s->x = (uint16_t)((read + 2u) & 0xFFu);
    read = (uint8_t)((read + 2u) & 0x1Eu);
    s->a = (uint16_t)((s->a & 0xFF00u) | read);
    s->z = read == 0u;
    s->n = false;
    mmx_wram_w8(s, WRAM_APU_QUEUE_READ, read);
}
