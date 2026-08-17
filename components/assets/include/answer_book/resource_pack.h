#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define AB_RESOURCE_PACK_VERSION 1u
#define AB_BACKGROUND_RESOURCE_COUNT 6u
#define AB_ANSWER_RESOURCE_COUNT 24u
#define AB_RESOURCE_PACK_ENTRY_COUNT 30u

typedef enum {
    AB_RESOURCE_BACKGROUND = 1,
    AB_RESOURCE_ANSWER = 2,
} ab_resource_type_t;

typedef enum {
    AB_PIXEL_RGB565 = 1,
    AB_PIXEL_I4 = 2,
} ab_pixel_format_t;

typedef struct {
    const uint8_t *base;
    size_t total_size;
    uint16_t entry_count;
    uint32_t index_offset;
    uint32_t data_offset;
    uint32_t index_crc;
    uint32_t data_crc;
} ab_resource_pack_t;

typedef struct {
    const uint8_t *data;
    size_t data_size;
    uint16_t width;
    uint16_t height;
    uint32_t stride;
    ab_pixel_format_t pixel_format;
} ab_resource_view_t;

bool ab_resource_pack_parse(
    const uint8_t *data,
    size_t available_size,
    ab_resource_pack_t *pack);

bool ab_resource_pack_probe(
    const uint8_t *header,
    size_t header_size,
    size_t available_size,
    ab_resource_pack_t *metadata);

bool ab_resource_pack_find(
    const ab_resource_pack_t *pack,
    ab_resource_type_t resource_type,
    uint16_t resource_id,
    ab_resource_view_t *view);
