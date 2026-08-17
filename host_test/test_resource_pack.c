#include "answer_book/resource_pack.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 32u
#define ENTRY_SIZE 24u
#define ENTRY_COUNT 30u

static void put_u16(uint8_t *data, size_t offset, uint16_t value)
{
    data[offset] = (uint8_t)value;
    data[offset + 1] = (uint8_t)(value >> 8);
}

static void put_u32(uint8_t *data, size_t offset, uint32_t value)
{
    data[offset] = (uint8_t)value;
    data[offset + 1] = (uint8_t)(value >> 8);
    data[offset + 2] = (uint8_t)(value >> 16);
    data[offset + 3] = (uint8_t)(value >> 24);
}

static uint32_t test_crc32(const uint8_t *data, size_t size)
{
    uint32_t crc = UINT32_MAX;
    for (size_t index = 0; index < size; ++index) {
        crc ^= data[index];
        for (unsigned bit = 0; bit < 8; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
}

static uint8_t *make_pack(size_t *size_out)
{
    const size_t index_offset = HEADER_SIZE;
    const size_t data_offset = index_offset + ENTRY_COUNT * ENTRY_SIZE;
    const size_t background_size = 240u * 320u * 2u;
    const size_t answer_size = 64u + 80u * 104u;
    const size_t total_size = data_offset + 6u * background_size + 24u * answer_size;
    uint8_t *pack = calloc(total_size, 1);
    assert(pack != NULL);
    memcpy(pack, "ABRP", 4);
    put_u16(pack, 4, 1);
    put_u16(pack, 6, ENTRY_COUNT);
    put_u32(pack, 8, index_offset);
    put_u32(pack, 12, data_offset);
    put_u32(pack, 16, total_size);

    size_t cursor = data_offset;
    for (unsigned index = 0; index < ENTRY_COUNT; ++index) {
        const size_t entry = index_offset + index * ENTRY_SIZE;
        const bool background = index < 6;
        pack[entry] = background ? AB_RESOURCE_BACKGROUND : AB_RESOURCE_ANSWER;
        pack[entry + 1] = background ? AB_PIXEL_RGB565 : AB_PIXEL_I4;
        put_u16(pack, entry + 2, background ? index : index - 6);
        put_u16(pack, entry + 4, background ? 240 : 160);
        put_u16(pack, entry + 6, background ? 320 : 104);
        put_u32(pack, entry + 8, background ? 480 : 80);
        put_u32(pack, entry + 12, cursor);
        const size_t length = background ? background_size : answer_size;
        put_u32(pack, entry + 16, length);
        memset(pack + cursor, (int)(index + 1), length);
        cursor += length;
    }
    put_u32(pack, 20, test_crc32(pack + index_offset, data_offset - index_offset));
    put_u32(pack, 24, test_crc32(pack + data_offset, total_size - data_offset));
    *size_out = total_size;
    return pack;
}

static void refresh_index_crc(uint8_t *pack)
{
    put_u32(pack, 20, test_crc32(pack + HEADER_SIZE, ENTRY_COUNT * ENTRY_SIZE));
}

int main(void)
{
    size_t size = 0;
    uint8_t *pack = make_pack(&size);
    ab_resource_pack_t parsed;
    ab_resource_pack_t metadata;
    assert(ab_resource_pack_probe(pack, HEADER_SIZE, size, &metadata));
    assert(metadata.total_size == size);
    assert(ab_resource_pack_parse(pack, size, &parsed));
    assert(parsed.total_size == size);
    assert(parsed.entry_count == ENTRY_COUNT);

    ab_resource_view_t view;
    assert(ab_resource_pack_find(&parsed, AB_RESOURCE_BACKGROUND, 5, &view));
    assert(view.width == 240 && view.height == 320);
    assert(view.data[0] == 6);
    assert(ab_resource_pack_find(&parsed, AB_RESOURCE_ANSWER, 23, &view));
    assert(view.width == 160 && view.height == 104);
    assert(view.data[0] == 30);
    assert(!ab_resource_pack_find(&parsed, AB_RESOURCE_ANSWER, 24, &view));

    pack[size - 1] ^= 1;
    assert(!ab_resource_pack_parse(pack, size, &parsed));
    pack[size - 1] ^= 1;

    pack[HEADER_SIZE + ENTRY_SIZE] = pack[HEADER_SIZE];
    put_u16(pack, HEADER_SIZE + ENTRY_SIZE + 2, 0);
    refresh_index_crc(pack);
    assert(!ab_resource_pack_parse(pack, size, &parsed));
    pack[HEADER_SIZE + ENTRY_SIZE] = AB_RESOURCE_BACKGROUND;
    put_u16(pack, HEADER_SIZE + ENTRY_SIZE + 2, 1);

    put_u16(pack, HEADER_SIZE + 4, 239);
    refresh_index_crc(pack);
    assert(!ab_resource_pack_parse(pack, size, &parsed));
    free(pack);
    return 0;
}
