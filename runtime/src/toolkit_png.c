/* Minimal PNG writer: 8-bit RGBA, filter 0, stored zlib blocks. */
#include "toolkit_png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t toolkit_crc_table[256];
static int toolkit_crc_ready;

static void toolkit_crc_init(void)
{
    if (toolkit_crc_ready)
        return;
    for (uint32_t byte = 0; byte < 256u; byte++) {
        uint32_t value = byte;
        for (int bit = 0; bit < 8; bit++)
            value = (value & 1u) ? 0xEDB88320u ^ (value >> 1) : value >> 1;
        toolkit_crc_table[byte] = value;
    }
    toolkit_crc_ready = 1;
}

static uint32_t toolkit_adler32(const uint8_t *data, size_t length)
{
    uint32_t low = 1u, high = 0u;
    for (size_t index = 0; index < length; index++) {
        low = (low + data[index]) % 65521u;
        high = (high + low) % 65521u;
    }
    return (high << 16) | low;
}

static void toolkit_put_be32(uint8_t *buffer, uint32_t value)
{
    buffer[0] = (uint8_t)(value >> 24);
    buffer[1] = (uint8_t)(value >> 16);
    buffer[2] = (uint8_t)(value >> 8);
    buffer[3] = (uint8_t)value;
}

static int toolkit_write_chunk(FILE *file, const char type[4], const uint8_t *payload, size_t length)
{
    uint8_t header[8];
    toolkit_put_be32(header, (uint32_t)length);
    memcpy(header + 4, type, 4);
    if (fwrite(header, 1, sizeof(header), file) != sizeof(header))
        return -1;
    if (length && fwrite(payload, 1, length, file) != length)
        return -1;
    /* CRC covers the chunk type and its payload, not the length field. */
    toolkit_crc_init();
    uint32_t crc = 0xFFFFFFFFu;
    for (const uint8_t *cursor = (const uint8_t *)type; cursor < (const uint8_t *)type + 4; cursor++)
        crc = toolkit_crc_table[(crc ^ *cursor) & 0xFFu] ^ (crc >> 8);
    for (size_t index = 0; index < length; index++)
        crc = toolkit_crc_table[(crc ^ payload[index]) & 0xFFu] ^ (crc >> 8);
    uint8_t trailer[4];
    toolkit_put_be32(trailer, crc ^ 0xFFFFFFFFu);
    return fwrite(trailer, 1, sizeof(trailer), file) == sizeof(trailer) ? 0 : -1;
}

int toolkit_png_write_rgba(const char *path, const uint8_t *pixels, int width, int height)
{
    if (!path || !pixels || width <= 0 || height <= 0)
        return -1;
    size_t row_bytes = (size_t)width * 4u;
    size_t raw_length = (size_t)height * (row_bytes + 1u);
    uint8_t *raw = malloc(raw_length);
    if (!raw)
        return -1;
    for (int row = 0; row < height; row++) {
        uint8_t *destination = raw + (size_t)row * (row_bytes + 1u);
        destination[0] = 0;   /* filter type 0 (None) */
        memcpy(destination + 1, pixels + (size_t)row * row_bytes, row_bytes);
    }

    /* zlib stream: header + stored deflate blocks (max 65535 bytes each) + adler32. */
    size_t block_count = (raw_length + 65534u) / 65535u;
    size_t deflate_length = 2u + block_count * 5u + raw_length + 4u;
    uint8_t *deflate = malloc(deflate_length);
    if (!deflate) {
        free(raw);
        return -1;
    }
    size_t used = 0;
    deflate[used++] = 0x78;
    deflate[used++] = 0x01;
    size_t offset = 0;
    while (offset < raw_length) {
        size_t block = raw_length - offset;
        if (block > 65535u)
            block = 65535u;
        int final = (offset + block) >= raw_length;
        deflate[used++] = final ? 0x01 : 0x00;
        deflate[used++] = (uint8_t)(block & 0xFFu);
        deflate[used++] = (uint8_t)((block >> 8) & 0xFFu);
        deflate[used++] = (uint8_t)(~block & 0xFFu);
        deflate[used++] = (uint8_t)((~block >> 8) & 0xFFu);
        memcpy(deflate + used, raw + offset, block);
        used += block;
        offset += block;
    }
    toolkit_put_be32(deflate + used, toolkit_adler32(raw, raw_length));
    used += 4u;
    free(raw);

    FILE *file = fopen(path, "wb");
    if (!file) {
        free(deflate);
        return -1;
    }
    static const uint8_t signature[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    uint8_t header[13];
    toolkit_put_be32(header, (uint32_t)width);
    toolkit_put_be32(header + 4, (uint32_t)height);
    header[8] = 8;    /* bit depth */
    header[9] = 6;    /* colour type: RGBA */
    header[10] = 0;   /* compression: deflate */
    header[11] = 0;   /* filter method: adaptive */
    header[12] = 0;   /* interlace: none */
    int result = 0;
    if (fwrite(signature, 1, sizeof(signature), file) != sizeof(signature))
        result = -1;
    if (!result && toolkit_write_chunk(file, "IHDR", header, sizeof(header)) != 0)
        result = -1;
    if (!result && toolkit_write_chunk(file, "IDAT", deflate, used) != 0)
        result = -1;
    if (!result && toolkit_write_chunk(file, "IEND", NULL, 0) != 0)
        result = -1;
    fclose(file);
    free(deflate);
    return result;
}
