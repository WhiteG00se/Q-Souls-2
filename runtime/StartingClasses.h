#pragma once

// Little-endian PARAM files arrive here after the game loads regulation data.
// Only the eight starting classes change. Default, gifts and NPCs stay intact.
static unsigned long long paramNumber(const BYTE *p, size_t width)
{
    unsigned long long value = 0;
    memcpy(&value, p, width);
    return value;
}

static BOOL applyClasses(BYTE *data, size_t size)
{
    static const char type[] = "PLAYER_STATUS_PARAM";
    static const unsigned ids[] = {20,30,50,70,80,90,100,110};
    BYTE *rows[8] = {0};
    if (!data || size < 64 || data[0x2c]) return FALSE;
    unsigned flags = data[0x2d];
    size_t name = flags & 0x80 ? paramNumber(data + 16, 8) : 12;
    if (name > size - sizeof(type) || memcmp(data + name, type, sizeof(type))) return FALSE;

    size_t count = paramNumber(data + 10, 2);
    size_t header = (flags & 4) || (flags & 3) == 3 ? 64 : 48;
    size_t width = flags & 4 ? 8 : 4;
    size_t stride = width * 3;
    if (count < 8 || count > (size - header) / stride) return FALSE;
    size_t end = header + count * stride;
    for (size_t i = 0; i < count; ++i) {
        BYTE *entry = data + header + i * stride;
        unsigned id = (unsigned)paramNumber(entry, 4);
        for (size_t j = 0; j < 8; ++j) {
            if (id != ids[j]) continue;
            size_t offset = paramNumber(entry + width, width);
            if (rows[j] || offset < end || offset > size - 28) return FALSE;
            rows[j] = data + offset;
        }
    }
    for (size_t i = 0; i < 8; ++i)
        if (!rows[i] || (i && rows[i] < rows[i-1] + 28)) return FALSE;

    // PLAYER_STATUS_PARAM: SL, VGR, reserved dword, END, ATN, VIT, STR, DEX, INT, FTH, ADP.
    static const WORD levelAndVigor[] = {1,6};
    static const WORD attributes[] = {6,6,6,6,6,6,6,6};
    for (size_t i = 0; i < 8; ++i) {
        memcpy(rows[i] + 4, levelAndVigor, sizeof(levelAndVigor));
        memcpy(rows[i] + 12, attributes, sizeof(attributes));
    }
    return TRUE;
}

typedef BOOLEAN (*LoadParam)(void *, BYTE *, int);
static LoadParam loadParam;
static BOOLEAN loadClassParam(void *resource, BYTE *data, int size)
{
    if (size > 0) applyClasses(data, (size_t)size);
    return loadParam(resource, data, size);
}
