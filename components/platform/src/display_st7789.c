#include "platform_internal.h"

#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ab_display";
static esp_lcd_panel_handle_t s_panel;
static esp_lcd_panel_io_handle_t s_io;
static bool s_backlight_ready;

typedef struct {
    uint8_t command;
    uint8_t data[16];
    uint8_t length;
    uint16_t delay_ms;
} panel_command_t;

static const panel_command_t PANEL_TUNING[] = {
    {0xB2, {0x05, 0x05, 0x00, 0x33, 0x33}, 5, 0},
    {0xB7, {0x35}, 1, 0},
    {0xBB, {0x21}, 1, 0},
    {0xC0, {0x2C}, 1, 0},
    {0xC2, {0x01}, 1, 0},
    {0xC3, {0x0B}, 1, 0},
    {0xC4, {0x20}, 1, 0},
    {0xC6, {0x0F}, 1, 0},
    {0xD0, {0xA7, 0xA1}, 2, 0},
    {0xD0, {0xA4, 0xA1}, 2, 0},
    {0xD6, {0xA1}, 1, 0},
    {0xE0, {0xD0, 0x04, 0x08, 0x0A, 0x09, 0x05, 0x2D, 0x43,
            0x49, 0x09, 0x16, 0x15, 0x26, 0x2B}, 14, 0},
    {0xE1, {0xD0, 0x03, 0x09, 0x0A, 0x0A, 0x06, 0x2E, 0x44,
            0x40, 0x3A, 0x15, 0x15, 0x26, 0x2A}, 14, 10},
};

static bool init_backlight(int gpio)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel = {
        .gpio_num = gpio,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    return gpio >= 0 && ledc_timer_config(&timer) == ESP_OK
        && ledc_channel_config(&channel) == ESP_OK;
}

bool ab_display_init(const ab_board_t *board)
{
    if (board == NULL) {
        return false;
    }
    const spi_bus_config_t bus = {
        .mosi_io_num = board->lcd_mosi,
        .miso_io_num = -1,
        .sclk_io_num = board->lcd_sclk,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = (int)(board->lcd_w * 80u * 2u),
    };
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) {
        ESP_LOGE(TAG, "SPI bus init failed");
        return false;
    }
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = board->lcd_cs,
        .dc_gpio_num = board->lcd_dc,
        .spi_mode = 0,
        .pclk_hz = (int)board->lcd_pclk_hz,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    if (esp_lcd_new_panel_io_spi(
            (esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &s_io)
        != ESP_OK) {
        ESP_LOGE(TAG, "panel IO init failed");
        return false;
    }
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = board->lcd_rst,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    if (esp_lcd_new_panel_st7789(s_io, &panel_config, &s_panel) != ESP_OK
        || esp_lcd_panel_reset(s_panel) != ESP_OK
        || esp_lcd_panel_init(s_panel) != ESP_OK) {
        ESP_LOGE(TAG, "ST7789 init failed");
        return false;
    }
    for (size_t index = 0;
         index < sizeof(PANEL_TUNING) / sizeof(PANEL_TUNING[0]); ++index) {
        const panel_command_t *command = &PANEL_TUNING[index];
        if (esp_lcd_panel_io_tx_param(
                s_io, command->command, command->data, command->length)
            != ESP_OK) {
            return false;
        }
        if (command->delay_ms != 0) {
            vTaskDelay(pdMS_TO_TICKS(command->delay_ms));
        }
    }
    esp_lcd_panel_invert_color(s_panel, true);
    esp_lcd_panel_set_gap(s_panel, 0, 0);
    esp_lcd_panel_disp_on_off(s_panel, true);
    s_backlight_ready = init_backlight(board->lcd_bl);
    ESP_LOGI(TAG, "ST7789 ready %ux%u", board->lcd_w, board->lcd_h);
    return s_backlight_ready;
}

void *ab_display_panel_handle(void) { return s_panel; }
void *ab_display_io_handle(void) { return s_io; }

void ab_display_set_backlight(uint8_t percent)
{
    if (!s_backlight_ready) return;
    if (percent > 100) percent = 100;
    const uint32_t duty = (1023u * percent) / 100u;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

