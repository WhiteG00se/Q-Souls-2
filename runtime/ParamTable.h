#pragma once

// Bounds-checked reader for the little-endian PARAM files in Scholar's regulation data.
typedef struct { BYTE *data; size_t size, count, header, width, rows; } ParamTable;

static unsigned long long paramNumber(const BYTE *p, size_t width)
{
    unsigned long long value = 0;
    memcpy(&value, p, width);
    return value;
}

static BOOL openParam(ParamTable *table, BYTE *data, size_t size, const char *type)
{
    if (!data || size < 64 || data[0x2c]) return FALSE;
    unsigned flags = data[0x2d];
    size_t name = flags & 0x80 ? paramNumber(data + 16, 8) : 12, length = strlen(type) + 1;
    if (name > size - length || memcmp(data + name, type, length)) return FALSE;
    table->data = data;
    table->size = size;
    table->count = paramNumber(data + 10, 2);
    table->header = (flags & 4) || (flags & 3) == 3 ? 64 : 48;
    table->width = flags & 4 ? 8 : 4;
    if (table->count > (size - table->header) / (table->width * 3)) return FALSE;
    table->rows = table->header + table->count * table->width * 3;
    return TRUE;
}

// Returns NULL when the row does not fit inside the file.
static BYTE *paramRow(const ParamTable *table, size_t index, size_t rowSize, unsigned *id)
{
    BYTE *entry = table->data + table->header + index * table->width * 3;
    size_t offset = paramNumber(entry + table->width, table->width);
    *id = (unsigned)paramNumber(entry, 4);
    if (rowSize > table->size || offset < table->rows || offset > table->size - rowSize) return NULL;
    return table->data + offset;
}
