#include "answer_book/assets.h"

#include "answer_book/asset_policy.h"

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"

#include <string.h>

#define AB_SEED_OFFSET 0x1a0000u
#define AB_ASSET_PARTITION_LABEL "answer_assets"
#define AB_COPY_CHUNK 4096u

typedef struct {
    const uint8_t *mapped;
    esp_partition_mmap_handle_t handle;
    ab_resource_pack_t pack;
    bool valid;
} mapped_pack_t;

static const char *TAG = "ab_assets";
static mapped_pack_t s_installed;

static void release_mapping(mapped_pack_t *mapping)
{
    if (mapping->mapped != NULL) esp_partition_munmap(mapping->handle);
    *mapping = (mapped_pack_t){0};
}

static bool probe_pack(
    const esp_partition_t *partition,
    size_t offset,
    size_t available,
    ab_resource_pack_t *metadata)
{
    uint8_t header[32];
    if (available < sizeof(header)
        || esp_partition_read(partition, offset, header, sizeof(header)) != ESP_OK) return false;
    return ab_resource_pack_probe(header, sizeof(header), available, metadata);
}

static bool map_pack(
    const esp_partition_t *partition,
    size_t offset,
    size_t available,
    const ab_resource_pack_t *probed,
    mapped_pack_t *mapping)
{
    *mapping = (mapped_pack_t){0};
    ab_resource_pack_t metadata;
    if (probed == NULL) {
        if (!probe_pack(partition, offset, available, &metadata)) return false;
        probed = &metadata;
    }
    const void *mapped = NULL;
    esp_partition_mmap_handle_t handle = 0;
    const esp_err_t result = esp_partition_mmap(
        partition, offset, probed->total_size,
        ESP_PARTITION_MMAP_DATA, &mapped, &handle);
    if (result != ESP_OK) return false;
    mapping->mapped = mapped;
    mapping->handle = handle;
    mapping->valid = ab_resource_pack_parse(
        mapped, probed->total_size, &mapping->pack);
    if (!mapping->valid) release_mapping(mapping);
    return mapping->valid;
}

static bool install_seed(
    const esp_partition_t *destination,
    const mapped_pack_t *seed)
{
    const size_t erase_size = (seed->pack.total_size + AB_COPY_CHUNK - 1u)
        & ~(AB_COPY_CHUNK - 1u);
    if (erase_size > destination->size) return false;
    uint8_t *buffer = heap_caps_malloc(
        AB_COPY_CHUNK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (buffer == NULL) return false;
    esp_err_t result = esp_partition_erase_range(destination, 0, erase_size);
    size_t offset = 0;
    while (result == ESP_OK && offset < seed->pack.total_size) {
        size_t chunk = seed->pack.total_size - offset;
        if (chunk > AB_COPY_CHUNK) chunk = AB_COPY_CHUNK;
        memcpy(buffer, seed->mapped + offset, chunk);
        result = esp_partition_write(destination, offset, buffer, chunk);
        offset += chunk;
    }
    heap_caps_free(buffer);
    return result == ESP_OK;
}

bool ab_assets_init(void)
{
    release_mapping(&s_installed);
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *destination = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA,
        ESP_PARTITION_SUBTYPE_ANY,
        AB_ASSET_PARTITION_LABEL);
    if (running == NULL || destination == NULL
        || running->size <= AB_SEED_OFFSET) {
        ESP_LOGE(TAG, "required factory or asset partition is missing");
        return false;
    }

    mapped_pack_t installed = {0};
    ab_resource_pack_t seed_metadata;
    const bool seed_header_valid = probe_pack(
        running, AB_SEED_OFFSET, running->size - AB_SEED_OFFSET,
        &seed_metadata);
    map_pack(destination, 0, destination->size, NULL, &installed);
    ab_asset_install_decision_t decision = ab_asset_install_decision(
        seed_header_valid ? &seed_metadata : NULL,
        installed.valid ? &installed.pack : NULL);

    if (decision == AB_ASSET_INSTALL_SEED) {
        mapped_pack_t seed = {0};
        if (!map_pack(
                running, AB_SEED_OFFSET, running->size - AB_SEED_OFFSET,
                &seed_metadata, &seed)) {
            if (installed.valid) {
                ESP_LOGW(TAG, "invalid seed; keeping installed resources");
                decision = AB_ASSET_USE_INSTALLED;
            } else {
                ESP_LOGE(TAG, "resource seed validation failed");
                return false;
            }
        }
        if (decision == AB_ASSET_INSTALL_SEED) {
            release_mapping(&installed);
            if (!install_seed(destination, &seed)
                || !map_pack(destination, 0, destination->size, NULL, &installed)) {
                ESP_LOGE(TAG, "resource installation or validation failed");
                release_mapping(&seed);
                release_mapping(&installed);
                return false;
            }
            ESP_LOGI(TAG, "installed %u resource bytes", (unsigned)installed.pack.total_size);
        }
        release_mapping(&seed);
    }
    if (decision == AB_ASSET_UNAVAILABLE) {
        release_mapping(&installed);
        ESP_LOGE(TAG, "no valid resource seed or installed pack");
        return false;
    }
    s_installed = installed;
    ESP_LOGI(TAG, "using %u installed resources", (unsigned)s_installed.pack.entry_count);
    return true;
}

bool ab_assets_ready(void)
{
    return s_installed.valid;
}

bool ab_assets_get(
    ab_resource_type_t resource_type,
    uint16_t resource_id,
    ab_resource_view_t *view)
{
    return s_installed.valid
        && ab_resource_pack_find(&s_installed.pack, resource_type, resource_id, view);
}
