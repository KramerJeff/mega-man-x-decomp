#include "sound_host.h"

#include <string.h>

#define CYCLES_PER_SAMPLE 32u
#define CYCLES_PER_TICK (SOUND_SAMPLES_PER_TICK * CYCLES_PER_SAMPLE)

static SoundHost *opened;

static void write_chip(void *chip, uint8_t reg, uint8_t value) {
    dsp_write((Dsp *)chip, reg, value);
}

static uint8_t read_chip(void *chip, uint8_t reg) {
    return dsp_read((Dsp *)chip, reg);
}

void sound_host_open(SoundHost *sound, Apu *chip) {
    memset(sound, 0, sizeof(*sound));
    sound->chip = chip;
    sound->command_limit = NO_COMMAND_LIMIT;
    sound->driver.ram = chip->ram;
    sound->driver.chip = chip->dsp;
    sound->driver.write_chip = write_chip;
    sound->driver.read_chip = read_chip;
    sound_driver_reset(&sound->driver);
    opened = sound;
}

static void poll_driver(SoundHost *sound) {
    SoundDriver *d = &sound->driver;
    if (d->receiver == SOUND_RUNNING && d->in[0] != 0u) {
        if (sound->commands.count >= sound->command_limit) {
            sound_driver_run_tick(d);
            return;
        }
        log_command(&sound->commands, d->in);
    }
    sound_driver_poll(d);
}

void sound_host_run(SoundHost *sound, int cycles) {
    for (int i = 0; i < cycles; i++) {
        if (sound->chip->cycles++ % CYCLES_PER_SAMPLE == 0u) {
            dsp_cycle(sound->chip->dsp);
            poll_driver(sound);
        }
        if (++sound->tick_cycles == CYCLES_PER_TICK) {
            sound->tick_cycles = 0u;
            sound->driver.new_ticks++;
        }
    }
    poll_driver(sound);
}

int run_sound_cycles(Apu *apu, int cycles) {
    if (!opened || apu != opened->chip) {
        return apu_runCycles(apu, cycles);
    }
    sound_host_run(opened, cycles);
    return cycles;
}
