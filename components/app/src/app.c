#include "answer_book/app.h"

#include "answer_book/answer_picker.h"
#include "answer_book/app_policy.h"
#include "answer_book/assets.h"
#include "answer_book/audio_meter.h"
#include "answer_book/platform.h"
#include "answer_book/session.h"
#include "answer_book/ui.h"
#include "answer_book_answers.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdatomic.h>

#define AB_MIC_FRAME_SAMPLES 320
#define AB_MIC_FRAME_MS 20

static const char *TAG = "answer_book";
static ab_session_t s_session;
static ab_audio_meter_t s_meter;
static ab_answer_picker_t s_picker;
static portMUX_TYPE s_meter_lock = portMUX_INITIALIZER_UNLOCKED;
static atomic_bool s_microphone_active;
static atomic_uint s_microphone_generation;
static atomic_uint s_microphone_failed_generation;
static atomic_uint s_meter_units;
static TaskHandle_t s_microphone_task;
static bool s_screen_awake;
static bool s_ignore_wake_release;
static uint64_t s_last_activity_ms;

static void meter_reset(void)
{
    taskENTER_CRITICAL(&s_meter_lock);
    ab_audio_meter_reset(&s_meter);
    taskEXIT_CRITICAL(&s_meter_lock);
    atomic_store(&s_meter_units, 0);
}

static ab_audio_summary_t meter_snapshot(void)
{
    taskENTER_CRITICAL(&s_meter_lock);
    const ab_audio_summary_t summary = ab_audio_meter_snapshot(&s_meter);
    taskEXIT_CRITICAL(&s_meter_lock);
    return summary;
}

static void microphone_task(void *argument)
{
    (void)argument;
    static int16_t frame[AB_MIC_FRAME_SAMPLES];
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        const unsigned generation = atomic_load(&s_microphone_generation);
        while (atomic_load(&s_microphone_active)
            && generation == atomic_load(&s_microphone_generation)) {
            if (!ab_platform_microphone_read(frame, AB_MIC_FRAME_SAMPLES)) {
                atomic_store(&s_microphone_failed_generation, generation);
                atomic_store(&s_microphone_active, false);
                break;
            }
            if (!atomic_load(&s_microphone_active)
                || generation != atomic_load(&s_microphone_generation)) {
                break;
            }
            taskENTER_CRITICAL(&s_meter_lock);
            ab_audio_meter_push(
                &s_meter, frame, AB_MIC_FRAME_SAMPLES, AB_MIC_FRAME_MS);
            const ab_audio_summary_t summary = ab_audio_meter_snapshot(&s_meter);
            taskEXIT_CRITICAL(&s_meter_lock);
            atomic_store(
                &s_meter_units,
                ab_audio_level_units(summary.current_centidbfs));
        }
    }
}

static void start_question(uint8_t button, uint64_t now_ms)
{
    if (!ab_session_press(&s_session, button, now_ms)) return;
    meter_reset();
    const unsigned generation = atomic_fetch_add(&s_microphone_generation, 1u) + 1u;
    atomic_store(&s_microphone_failed_generation, 0);
    if (!ab_platform_microphone_ready() || s_microphone_task == NULL) {
        ab_session_audio_error(&s_session, now_ms);
        return;
    }
    atomic_store(&s_microphone_active, true);
    xTaskNotifyGive(s_microphone_task);
    ESP_LOGI(TAG, "question start button=%u generation=%u", button, generation);
}

static void finish_question(uint8_t button, uint64_t now_ms)
{
    atomic_store(&s_microphone_active, false);
    const ab_audio_summary_t summary = meter_snapshot();
    const ab_release_result_t result = ab_session_release(
        &s_session, button, now_ms, summary);
    if (result != AB_RELEASE_REVEAL) return;
    uint32_t random_value = ab_platform_random()
        ^ (uint32_t)now_ms
        ^ (summary.voiced_ms << 16)
        ^ (uint32_t)summary.peak_centidbfs;
    const size_t index = ab_answer_picker_next(
        &s_picker, AB_ANSWER_COUNT, random_value);
    if (index == SIZE_MAX) {
        ab_session_audio_error(&s_session, now_ms);
        return;
    }
    ab_session_set_answer(&s_session, index);
    ESP_LOGI(TAG, "question accepted held=%llums voiced=%lums peak=%ld answer=%u",
        (unsigned long long)(now_ms - ab_session_view(&s_session).started_ms),
        (unsigned long)summary.voiced_ms,
        (long)summary.peak_centidbfs,
        (unsigned)index);
}

static void process_button(ab_button_event_t event, uint64_t now_ms)
{
    s_last_activity_ms = now_ms;
    if (ab_app_consume_wake_press(
            s_screen_awake, event.action == AB_BUTTON_PRESS)) {
        s_screen_awake = true;
        s_ignore_wake_release = true;
        ab_platform_set_backlight(88);
        return;
    }
    if (event.action == AB_BUTTON_RELEASE && s_ignore_wake_release) {
        s_ignore_wake_release = false;
        return;
    }
    if (event.action == AB_BUTTON_PRESS) start_question(event.index, now_ms);
    else finish_question(event.index, now_ms);
}

static void render(uint64_t now_ms)
{
    if (!ab_platform_lvgl_lock(250)) return;
    ab_ui_render(
        ab_session_view(&s_session),
        (uint16_t)atomic_load(&s_meter_units),
        now_ms);
    ab_platform_lvgl_unlock();
}

void answer_book_app_run(void)
{
    atomic_init(&s_microphone_active, false);
    atomic_init(&s_microphone_generation, 0);
    atomic_init(&s_microphone_failed_generation, 0);
    atomic_init(&s_meter_units, 0);
    ab_session_init(&s_session);
    ab_audio_meter_reset(&s_meter);
    ab_answer_picker_init(&s_picker);
    const bool assets_ready = ab_assets_init();
    if (!assets_ready) ESP_LOGE(TAG, "visual resources unavailable");
    if (!ab_platform_init()) {
        ESP_LOGE(TAG, "hardware initialization failed");
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    if (!ab_platform_lvgl_lock(1000)) {
        ESP_LOGE(TAG, "LVGL lock failed during UI init");
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    const bool ui_ready = ab_ui_init();
    ab_platform_lvgl_unlock();
    if (!ui_ready) {
        ESP_LOGE(TAG, "UI initialization failed");
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    if (xTaskCreate(
            microphone_task, "answer_mic", 4096, NULL, 5, &s_microphone_task)
        != pdPASS) {
        ESP_LOGE(TAG, "microphone task creation failed");
        s_microphone_task = NULL;
    }
    const uint64_t started_ms = ab_platform_now_ms();
    s_screen_awake = true;
    s_ignore_wake_release = false;
    s_last_activity_ms = started_ms;
    render(started_ms);

    uint32_t rendered_revision = 0;
    uint8_t rendered_bucket = 255;
    uint64_t last_render_ms = 0;
    for (;;) {
        const uint64_t now_ms = ab_platform_now_ms();
        ab_button_event_t event;
        while (ab_platform_poll_button(&event)) process_button(event, now_ms);

        const unsigned failed = atomic_load(&s_microphone_failed_generation);
        if (failed != 0
            && failed == atomic_load(&s_microphone_generation)
            && ab_session_view(&s_session).state == AB_STATE_LISTENING) {
            ab_session_audio_error(&s_session, now_ms);
        }
        ab_session_tick(&s_session, now_ms);
        const ab_session_view_t view = ab_session_view(&s_session);
        if (s_screen_awake
            && ab_app_should_sleep(s_last_activity_ms, now_ms, view.state)) {
            ab_platform_set_backlight(0);
            s_screen_awake = false;
        }
        const uint8_t bucket = (uint8_t)(atomic_load(&s_meter_units) / 100u);
        const bool cadence = view.state == AB_STATE_LISTENING
            && now_ms - last_render_ms >= 33;
        if (cadence || ab_app_should_render(
                rendered_revision, view.revision, rendered_bucket, bucket)) {
            render(now_ms);
            rendered_revision = view.revision;
            rendered_bucket = bucket;
            last_render_ms = now_ms;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
