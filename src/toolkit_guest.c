/* Reversed Mods - guest-memory accessors for the runtime toolkit. */
#include "toolkit_guest.h"

#include "core/core.h"
#include "menu/menu.h"
#include "globals.h"

#include <string.h>

#define GUEST_TOOLKIT_NULL_GUARD 0x00010000u

extern uint32_t g_guest_mem_size;

int Guest_MemoryAvailable(void)
{
    return g_mem != NULL;
}

int Guest_MemoryRangeValid(uint32_t address, uint32_t length)
{
    return g_mem && address >= GUEST_TOOLKIT_NULL_GUARD &&
           address <= g_guest_mem_size && length <= g_guest_mem_size - address;
}

int Guest_MemoryReadBytes(uint32_t address, void *out, uint32_t length)
{
    if (!out || !Guest_MemoryRangeValid(address, length))
        return 0;
    memcpy(out, g_mem + address, length);
    return 1;
}

int Guest_MemoryWriteBytes(uint32_t address, const void *in, uint32_t length)
{
    if (!in || !Guest_MemoryRangeValid(address, length))
        return 0;
    memcpy(g_mem + address, in, length);
    return 1;
}

int Guest_MemoryFill(uint32_t address, uint32_t length, uint8_t value)
{
    if (!Guest_MemoryRangeValid(address, length))
        return 0;
    memset(g_mem + address, value, length);
    return 1;
}

int Guest_MemoryCopy(uint32_t destination, uint32_t source, uint32_t length)
{
    if (!Guest_MemoryRangeValid(destination, length) ||
        !Guest_MemoryRangeValid(source, length))
        return 0;
    memmove(g_mem + destination, g_mem + source, length);
    return 1;
}

int Guest_MemoryCopyString(uint32_t destination, uint32_t destination_size, uint32_t source)
{
    if (!destination_size || !Guest_MemoryRangeValid(destination, destination_size) ||
        !Guest_MemoryRangeValid(source, 1u))
        return 0;
    char text[256];
    uint32_t used = 0;
    while (used + 1u < sizeof text && used + 1u < destination_size) {
        uint8_t character = g_mem[source + used];
        text[used++] = (char)character;
        if (character == '\0')
            break;
    }
    text[used] = '\0';
    memcpy(g_mem + destination, text, used + 1u);
    return 1;
}

int Guest_MemoryReadU8(uint32_t address, uint8_t *out)
{
    if (!out || !Guest_MemoryRangeValid(address, 1u))
        return 0;
    *out = g_mem[address];
    return 1;
}

int Guest_MemoryReadU16(uint32_t address, uint16_t *out)
{
    return Guest_MemoryReadBytes(address, out, 2u);
}

int Guest_MemoryReadU32(uint32_t address, uint32_t *out)
{
    return Guest_MemoryReadBytes(address, out, 4u);
}

int Guest_MemoryReadU64(uint32_t address, uint64_t *out)
{
    return Guest_MemoryReadBytes(address, out, 8u);
}

int Guest_MemoryReadF32(uint32_t address, float *out)
{
    return Guest_MemoryReadBytes(address, out, 4u);
}

int Guest_MemoryReadF64(uint32_t address, double *out)
{
    return Guest_MemoryReadBytes(address, out, 8u);
}

int Guest_MemoryWriteU8(uint32_t address, uint8_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 1u);
}

int Guest_MemoryWriteU16(uint32_t address, uint16_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 2u);
}

int Guest_MemoryWriteU32(uint32_t address, uint32_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 4u);
}

int Guest_MemoryWriteU64(uint32_t address, uint64_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 8u);
}

int Guest_MemoryReadString(uint32_t address, char *out, size_t size)
{
    if (!out || !size || !Guest_MemoryRangeValid(address, 1u))
        return 0;
    size_t used = 0;
    while (used + 1u < size && Guest_MemoryRangeValid(address + (uint32_t)used, 1u)) {
        char character = (char)g_mem[address + (uint32_t)used];
        out[used++] = character;
        if (character == '\0')
            return 1;
    }
    out[used < size ? used : size - 1u] = '\0';
    return 1;
}

int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text)
{
    if (!text || !size || !Guest_MemoryRangeValid(address, size))
        return 0;
    size_t length = strlen(text);
    if (length + 1u > size)
        length = size - 1u;
    memcpy(g_mem + address, text, length);
    g_mem[address + (uint32_t)length] = '\0';
    return 1;
}

int Guest_HumanPosition(uint32_t human, double *x, double *y, double *z)
{
    return Guest_MemoryReadF64(human + 0x20u, x) &&
           Guest_MemoryReadF64(human + 0x28u, y) &&
           Guest_MemoryReadF64(human + 0x30u, z);
}

int Guest_TaskType(uint32_t task, uint16_t *type)
{
    return Guest_MemoryReadU16(task + 0x1cu, type);
}

int Guest_HumanSetPosition(uint32_t human, double x, double y, double z)
{
    return Guest_MemoryWriteBytes(human + 0x20u, &x, 8u) &&
           Guest_MemoryWriteBytes(human + 0x28u, &y, 8u) &&
           Guest_MemoryWriteBytes(human + 0x30u, &z, 8u);
}

int Guest_MenuManagerScreenState(uint32_t manager, uint32_t *screen, uint32_t *state)
{
    return Guest_MemoryReadU32(manager + 0x20u, screen) &&
           Guest_MemoryReadU32(manager + 0x28u, state);
}

int Guest_MenuManagerSetScreenState(uint32_t manager, uint32_t screen, uint32_t state)
{
    return Guest_MemoryWriteU32(manager + 0x20u, screen) &&
           Guest_MemoryWriteU32(manager + 0x28u, state);
}

uint32_t Guest_GameRoot(void)
{
    Game *game = Game_Get();
    if (!game)
        return 0u;
    uint32_t root = 0u;
    if (!Guest_MemoryReadU32(igi_guest_addr(game) + 0x44u, &root))
        return 0u;
    return root;
}

const char *Guest_MenuFontName(int list_font)
{
    return list_font ? string_font1_fnt_0053b574 : string_font3_fnt_0053b55c;
}

int Guest_TaskNameRead(uint32_t task, char *out, size_t size)
{
    return Guest_MemoryReadString(task + 0x54u, out, size);
}

void Guest_ListBoxTarget(uint32_t list_box)
{
    globalData_0057bbd8 = list_box;
}

int Guest_TaskNameWrite(uint32_t task, const char *text)
{
    return Guest_MemoryWriteString(task + 0x54u, 0x100u, text ? text : "");
}

int Guest_TaskNameClear(uint32_t task)
{
    return Guest_MemoryWriteU8(task + 0x54u, 0u);
}
