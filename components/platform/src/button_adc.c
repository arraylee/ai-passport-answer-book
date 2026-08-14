#include "platform_internal.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"

#define AB_BUTTON_COUNT 3
#define AB_BUTTON_DEBOUNCE_US 30000LL

static const uint16_t BUTTON_MV[AB_BUTTON_COUNT][2] = {
    {0, 150}, {150, 447}, {447, 1900},
};

static adc_oneshot_unit_handle_t s_adc;
static adc_channel_t s_channel;
static int s_candidate = -2;
static int s_stable = -1;
static int64_t s_candidate_since;
static bool s_pending_valid;
static ab_button_event_t s_pending;

static int sample_button(void)
{
    int raw = 0;
    if (s_adc == NULL || adc_oneshot_read(s_adc, s_channel, &raw) != ESP_OK) {
        return -1;
    }
    const int mv = raw * 3300 / 4095;
    for (int index = 0; index < AB_BUTTON_COUNT; ++index) {
        if (mv >= BUTTON_MV[index][0] && mv < BUTTON_MV[index][1]) return index;
    }
    return -1;
}

bool ab_button_init(const ab_board_t *board)
{
    if (board == NULL) return false;
    const adc_oneshot_unit_init_cfg_t unit = { .unit_id = ADC_UNIT_1 };
    if (adc_oneshot_new_unit(&unit, &s_adc) != ESP_OK) return false;
    s_channel = (adc_channel_t)board->btn_adc_channel;
    const adc_oneshot_chan_cfg_t channel = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_oneshot_config_channel(s_adc, s_channel, &channel) == ESP_OK;
}

bool ab_button_poll(ab_button_event_t *event)
{
    if (event == NULL) return false;
    if (s_pending_valid) {
        *event = s_pending;
        s_pending_valid = false;
        return true;
    }
    const int64_t now = esp_timer_get_time();
    const int sample = sample_button();
    if (sample != s_candidate) {
        s_candidate = sample;
        s_candidate_since = now;
        return false;
    }
    if (sample == s_stable || now - s_candidate_since < AB_BUTTON_DEBOUNCE_US) {
        return false;
    }
    const int previous = s_stable;
    s_stable = sample;
    if (previous >= 0 && sample >= 0) {
        *event = (ab_button_event_t){
            .index = (uint8_t)previous,
            .action = AB_BUTTON_RELEASE,
        };
        s_pending = (ab_button_event_t){
            .index = (uint8_t)sample,
            .action = AB_BUTTON_PRESS,
        };
        s_pending_valid = true;
        return true;
    }
    if (sample >= 0) {
        *event = (ab_button_event_t){
            .index = (uint8_t)sample,
            .action = AB_BUTTON_PRESS,
        };
        return true;
    }
    if (previous >= 0) {
        *event = (ab_button_event_t){
            .index = (uint8_t)previous,
            .action = AB_BUTTON_RELEASE,
        };
        return true;
    }
    return false;
}

