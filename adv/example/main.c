#include "audio/audio.h"
#include "battery/battery.h"
#include "lcd/colors.h"
#include "lcd/lcd.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "imu/imu.h"
#include "ir/ir.h"
#include "keyboard/keyboard.h"
#include "sd/sdcard.h"

#include <string.h>

static const char *TAG = "cardputer_adv";

static void draw_lcd_demo(void)
{
    static uint8_t checkerboard[16 * 16];

    const uint16_t display_width = LCD_WIDTH;
    const uint16_t display_height = LCD_HEIGHT;
    for (uint16_t y = 0; y < 16; ++y)
    {
        for (uint16_t x = 0; x < 16; ++x)
        {
            bool dark_square = ((x / 4U) + (y / 4U)) % 2U == 0U;
            checkerboard[y * 16U + x] = dark_square ? COLOR_ORANGE : COLOR_SKYBLUE;
        }
    }

    if (!lcd_set_backlight(100))
    {
        ESP_LOGW(TAG, "Backlight update failed");
    }

    lcd_fill(COLOR_BLACK);
    lcd_fill_rect(0, 0, display_width, 18, COLOR_BLUE);
    lcd_draw_line(0, 20, display_width - 1, 20, COLOR_DARKGREY);
    lcd_draw_pixel(0, 0, COLOR_RED);
    lcd_draw_pixel(display_width - 1, 0, COLOR_RED);
    lcd_draw_pixel(0, display_height - 1, COLOR_RED);
    lcd_draw_pixel(display_width - 1, display_height - 1, COLOR_RED);

    lcd_set_font(FONT_SMALL);
    lcd_draw_text(8, 3, "Cardputer ADV LCD demo", COLOR_WHITE, FONT_DEFAULT);

    lcd_fill_rect(8, 30, 74, 34, COLOR_DARKCYAN);
    lcd_draw_rect(8, 30, 74, 34, COLOR_CYAN);
    lcd_draw_text(18, 42, "RECT", COLOR_WHITE, FONT_DEFAULT);

    lcd_draw_circle(118, 47, 18, COLOR_YELLOW);
    lcd_fill_circle(164, 47, 16, COLOR_GREEN);
    lcd_fill_triangle(197, 63, 228, 63, 213, 27, COLOR_PINK);

    lcd_draw_line(8, 78, 88, 118, COLOR_RED);
    lcd_draw_line(8, 118, 88, 78, COLOR_SKYBLUE);

    lcd_blit(101, 84, 16, 16, checkerboard);
    lcd_draw_rect(100, 83, 18, 18, COLOR_WHITE);

    lcd_set_font(FONT_XTRA_SMALL);
    lcd_draw_char(124, 86, '*', COLOR_YELLOW, FONT_DEFAULT);
    lcd_draw_text(136, 87, "blit", COLOR_LIGHTGREY, FONT_DEFAULT);

    lcd_set_font(FONT_MEDIUM);
    const char *message = "Hello World";
    size_t message_len = strlen(message);
    uint16_t text_width = (uint16_t)(message_len * lcd_get_font_width());
    if (message_len > 1)
    {
        text_width = (uint16_t)(text_width + (message_len - 1U));
    }
    uint16_t text_x = (display_width - text_width) / 2U;
    uint16_t text_y = (uint16_t)(display_height - lcd_get_font_height() - 10U);
    lcd_draw_text(text_x, text_y, message, COLOR_WHITE, FONT_DEFAULT);

    lcd_swap();
    ESP_LOGI(TAG, "LCD demo drawn");
}

static void try_init(const char *name, esp_err_t err)
{
    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "%s initialized", name);
    }
    else
    {
        ESP_LOGW(TAG, "%s init failed: %s", name, esp_err_to_name(err));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting Cardputer ADV bring-up");

    bool lcd_ready = lcd_init();
    if (lcd_ready)
    {
        ESP_LOGI(TAG, "lcd initialized");
    }
    else
    {
        ESP_LOGW(TAG, "lcd init failed");
    }

    if (lcd_ready)
    {
        draw_lcd_demo();
    }
    else
    {
        ESP_LOGW(TAG, "LCD demo skipped");
    }

    try_init("keyboard", keyboard_init());
    try_init("audio", audio_init());
    try_init("imu", imu_init());
    try_init("battery", battery_init());
    try_init("ir", ir_init());

    esp_err_t sd_err = sdcard_mount();
    if (sd_err == ESP_OK)
    {
        ESP_LOGI(TAG, "SD card mounted at /sdcard");
    }
    else
    {
        ESP_LOGW(TAG, "SD mount skipped: %s", esp_err_to_name(sd_err));
    }

    while (true)
    {
        keyboard_event_t event = {0};
        bool has_event = false;
        if (keyboard_irq_asserted() &&
            keyboard_read_event(&event, &has_event) == ESP_OK && has_event)
        {
            if (event.ascii >= 32 && event.ascii <= 126)
            {
                ESP_LOGI(TAG, "Key %s code=%u ascii=%c",
                         event.pressed ? "down" : "up", event.keycode, event.ascii);
            }
            else
            {
                ESP_LOGI(TAG, "Key %s code=%u", event.pressed ? "down" : "up",
                         event.keycode);
            }
        }

        float battery_v = 0.0f;
        if (battery_read_voltage(&battery_v) == ESP_OK)
        {
            ESP_LOGI(TAG, "Battery %.2fV", (double)battery_v);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
