#include "sound_host.h"

#define HASH_FACTOR 16777619u

void log_command(CommandLog *log, const uint8_t *ports) {
    uint32_t hash = log->hashes[log->count % COMMAND_HISTORY];
    for (unsigned i = 0u; i < 4u; i++) {
        hash = (hash ^ ports[i]) * HASH_FACTOR;
    }
    log->count++;
    log->hashes[log->count % COMMAND_HISTORY] = hash;
}

bool same_commands(const CommandLog *a, const CommandLog *b) {
    uint32_t both = a->count < b->count ? a->count : b->count;
    return a->count - both <= 1u && b->count - both <= 1u && a->hashes[both % COMMAND_HISTORY] == b->hashes[both % COMMAND_HISTORY];
}
