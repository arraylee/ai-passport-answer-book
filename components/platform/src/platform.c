#include "answer_book/platform.h"

#include "platform_internal.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"

static const char *TAG = "ab_platform";
static bool s_microphone_ready;

bool ab_platform_init(void)
{
    const ab_board_t board = ab_board_default();
    const bool display_ok = ab_display_init(&board);
    const bool lvgl_ok = display_ok && ab_lvgl_init(&board);
    const bool button_ok = ab_button_init(&board);
    s_microphone_ready = ab_microphone_init(&board);
    ESP_LOGI(TAG, "init display=%d lvgl=%d button=%d microphone=%d",
        display_ok, lvgl_ok, button_ok, s_microphone_ready);
    if (display_ok) ab_display_set_backlight(88);
    return display_ok && lvgl_ok && button_ok;
}

bool ab_platform_poll_button(ab_button_event_t *event) { return ab_button_poll(event); }
bool ab_platform_microphone_ready(void) { return s_microphone_ready; }
bool ab_platform_microphone_read(int16_t *samples, size_t sample_count)
{
    return s_microphone_ready && ab_microphone_read(samples, sample_count);
}
uint64_t ab_platform_now_ms(void) { return (uint64_t)(esp_timer_get_time() / 1000); }
uint32_t ab_platform_random(void) { return esp_random(); }
bool ab_platform_lvgl_lock(int timeout_ms) { return ab_lvgl_lock(timeout_ms); }
void ab_platform_lvgl_unlock(void) { ab_lvgl_unlock(); }
void ab_platform_set_backlight(uint8_t percent) { ab_display_set_backlight(percent); }

