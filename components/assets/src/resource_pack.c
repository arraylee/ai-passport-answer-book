#include "answer_book/resource_pack.h"

#include <string.h>

#ifdef ESP_PLATFORM
#include "esp_rom_crc.h"
#endif

#define ABRP_HEADER_SIZE 32u
#define ABRP_ENTRY_SIZE 24u

static uint16_t read_u16(const uint8_t *data)
{
    return (uint16_t)data[0] | (uint16_t)((uint16_t)data[1] << 8);
}

static uint32_t read_u32(const uint8_t *data)
{
    return (uint32_t)data[0]
        | ((uint32_t)data[1] << 8)
        | ((uint32_t)data[2] << 16)
        | ((uint32_t)data[3] << 24);
}

static uint32_t crc32(const uint8_t *data, size_t size)
{
#ifdef ESP_PLATFORM
    return esp_rom_crc32_le(0, data, size);
#else
    uint32_t crc = UINT32_MAX;
    for (size_t index = 0; index < size; ++index) {
        crc ^= data[index];
        for (unsigned bit = 0; bit < 8; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
#endif
}

static bool valid_geometry(
    uint8_t type,
    uint8_t format,
    uint16_t id,
    uint16_t width,
    uint16_t height,
    uint32_t stride,
    uint32_t length)
{
    if (type == AB_RESOURCE_BACKGROUND && id < AB_BACKGROUND_RESOURCE_COUNT) {
        return format == AB_PIXEL_RGB565
            && width == 240u && height == 320u && stride == 480u
            && length == 240u * 320u * 2u;
    }
    if (type == AB_RESOURCE_ANSWER && id < AB_ANSWER_RESOURCE_COUNT) {
        return format == AB_PIXEL_I4
            && width == 160u && height == 104u && stride == 80u
            && length == 64u + 80u * 104u;
    }
    return false;
}

static const uint8_t *entry_at(const ab_resource_pack_t *pack, uint16_t index)
{
    return pack->base + pack->index_offset + (size_t)index * ABRP_ENTRY_SIZE;
}

bool ab_resource_pack_probe(
    const uint8_t *header,
    size_t header_size,
    size_t available_size,
    ab_resource_pack_t *metadata)
{
    if (header == NULL || metadata == NULL || header_size < ABRP_HEADER_SIZE
        || memcmp(header, "ABRP", 4) != 0) return false;
    const uint16_t count = read_u16(header + 6);
    const uint32_t index_offset = read_u32(header + 8);
    const uint32_t data_offset = read_u32(header + 12);
    const uint32_t total_size = read_u32(header + 16);
    if (read_u16(header + 4) != AB_RESOURCE_PACK_VERSION
        || count != AB_RESOURCE_PACK_ENTRY_COUNT
        || read_u32(header + 28) != 0u) return false;
    if (index_offset != ABRP_HEADER_SIZE) return false;
    const size_t index_size = (size_t)count * ABRP_ENTRY_SIZE;
    if (index_size > UINT32_MAX - index_offset) return false;
    if (index_offset + index_size != data_offset
        || data_offset > total_size || total_size > available_size) return false;
    *metadata = (ab_resource_pack_t){
        .total_size = total_size,
        .entry_count = count,
        .index_offset = index_offset,
        .data_offset = data_offset,
        .index_crc = read_u32(header + 20),
        .data_crc = read_u32(header + 24),
    };
    return true;
}

bool ab_resource_pack_parse(
    const uint8_t *data,
    size_t available_size,
    ab_resource_pack_t *pack)
{
    ab_resource_pack_t metadata;
    if (!ab_resource_pack_probe(
            data, available_size, available_size, &metadata)) return false;
    const uint16_t count = metadata.entry_count;
    const uint32_t index_offset = metadata.index_offset;
    const uint32_t data_offset = metadata.data_offset;
    const uint32_t total_size = metadata.total_size;
    const size_t index_size = (size_t)count * ABRP_ENTRY_SIZE;
    if (crc32(data + index_offset, index_size) != metadata.index_crc
        || crc32(data + data_offset, total_size - data_offset) != metadata.data_crc) return false;

    for (uint16_t index = 0; index < count; ++index) {
        const uint8_t *entry = data + index_offset + (size_t)index * ABRP_ENTRY_SIZE;
        const uint8_t type = entry[0];
        const uint8_t format = entry[1];
        const uint16_t id = read_u16(entry + 2);
        const uint16_t width = read_u16(entry + 4);
        const uint16_t height = read_u16(entry + 6);
        const uint32_t stride = read_u32(entry + 8);
        const uint32_t resource_offset = read_u32(entry + 12);
        const uint32_t length = read_u32(entry + 16);
        if (read_u32(entry + 20) != 0u
            || !valid_geometry(type, format, id, width, height, stride, length)) return false;
        if (resource_offset < data_offset
            || resource_offset > total_size
            || length > total_size - resource_offset) return false;
        for (uint16_t prior = 0; prior < index; ++prior) {
            const uint8_t *other = data + index_offset + (size_t)prior * ABRP_ENTRY_SIZE;
            if (other[0] == type && read_u16(other + 2) == id) return false;
        }
    }
    metadata.base = data;
    *pack = metadata;
    return true;
}

bool ab_resource_pack_find(
    const ab_resource_pack_t *pack,
    ab_resource_type_t resource_type,
    uint16_t resource_id,
    ab_resource_view_t *view)
{
    if (pack == NULL || pack->base == NULL || view == NULL) return false;
    for (uint16_t index = 0; index < pack->entry_count; ++index) {
        const uint8_t *entry = entry_at(pack, index);
        if (entry[0] != (uint8_t)resource_type || read_u16(entry + 2) != resource_id) continue;
        const uint32_t offset = read_u32(entry + 12);
        *view = (ab_resource_view_t){
            .data = pack->base + offset,
            .data_size = read_u32(entry + 16),
            .width = read_u16(entry + 4),
            .height = read_u16(entry + 6),
            .stride = read_u32(entry + 8),
            .pixel_format = (ab_pixel_format_t)entry[1],
        };
        return true;
    }
    return false;
}
