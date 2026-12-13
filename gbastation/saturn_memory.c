#include "memory.h"
#include <stdbool.h>
#include <stdint.h>

/* Supply a bus-ordered snapshot. SH-2 WRAM is stored in host-order words. */
bool tico_work_ram(unsigned region, const uint8_t **data, size_t *size, uint32_t *base, uint32_t *bank)
{
    static uint8_t snapshot[0x100000];
    if (region > 1) return false;
    uint8_t *ram = region ? HighWram : LowWram;
    if (!ram) return false;
    for (unsigned i = 0; i < sizeof(snapshot); ++i) snapshot[i] = T2ReadByte(ram, i);
    *data = snapshot;
    *size = sizeof(snapshot);
    *base = region ? 0x06000000 : 0x00200000;
    *bank = 0;
    return true;
}

bool tico_write_work_ram(uint32_t addr, uint32_t bank, unsigned width, uint32_t value)
{
    const uint32_t base = addr & 0xfff00000u;
    uint8_t *ram = base == 0x06000000 ? HighWram : base == 0x00200000 ? LowWram : NULL;
    const uint32_t offset = addr - base;
    if (!ram || bank || (width != 1 && width != 2 && width != 4) || offset > 0x100000 - width)
        return false;
    for (unsigned i = 0; i < width; ++i)
        T2WriteByte(ram, offset+i, (uint8_t)(value >> (8*(width-1-i))));
    return true;
}

// The WoPlay host saves achievement progress separately from the YSS payload.
#include "retroachievements/yabause_ra_integration_cwrapper.h"
size_t YabauseRA_GetProgressSize(void) { return 0; }
int YabauseRA_SerializeProgress(uint8_t *data, size_t size) { return size == 0; }
int YabauseRA_DeserializeProgress(const uint8_t *data, size_t size) { return size == 0; }
