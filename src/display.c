
#include <sys/time.h>
#include <time.h>

#include "esp_log.h"
#include "bt_sink_av.h"
#include "esp_timer.h"
#include "esp_sleep.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/event_groups.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display.h"
#include "main.h"

static const char* TAG = "display";


static uint8_t display_mode = DISPLAY_MODE_BOOT;
TaskHandle_t display_task_h = NULL;

static uint8_t seven_segment_digits[] = {
    0b00111111,
    0b00000110,
    0b01011011,
    0b01001111,
    0b01100110,
    0b01101101,
    0b01111101,
    0b00000111,
    0b01111111,
    0b01101111
};

static uint8_t boot_anim_phase = 0;

static void send_boot_anim_phase_to_display() {
    uint8_t data[10] = {
            0x01,
            0b01011000, // lowercase c
            0x02,
            0b01011100, // lowercase 0
            0x03,
            0b00110111, // letter N
            0x04,
            0x00, // place for the anim
            0x10,
            0x00,
        };

        
        switch (boot_anim_phase) {
            case 1:
            data[7] = 0b00001000;
            break;
            case 2:
            data[7] = 0b01001000;
            break;
            case 3:
            data[7] = 0b01001001;
            boot_anim_phase = 0;
            break;
            default:
            boot_anim_phase = 0;
            break;
        }

        uart_write_bytes(UART_NUM_1, (const char*)data, 10);
        boot_anim_phase += 1;
}


static void send_time_to_display() {
    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);
    uint8_t data[10] = {
        0x01,
        (timeinfo.tm_hour / 10) % 10,
        0x02,
        timeinfo.tm_hour % 10,
        0x03,
        (timeinfo.tm_min / 10) % 10,
        0x04,
        timeinfo.tm_min % 10,
        0x10,
        0x01,
    };
    data[1] = data[1] < 10 ? seven_segment_digits[data[1]] : 0b00010000;
    data[3] = data[3] < 10 ? seven_segment_digits[data[3]] : 0b00010000;
    data[5] = data[5] < 10 ? seven_segment_digits[data[5]] : 0b00010000;
    data[7] = data[7] < 10 ? seven_segment_digits[data[7]] : 0b00010000;
    uart_write_bytes(UART_NUM_1, (const char*)data, 10);
}

static void send_volume_to_display() {
    uint32_t vol_percent = ((uint32_t)s_volume * 100 / 0x7f) % 101;
    uint8_t vol_tens = vol_percent / 10;
    uint8_t vol_ones = vol_percent % 10;

    // send volume over uart
    uint8_t data[10] = {
        0x01,
        0b00011100, // lowercase v/u
        0x02,
        0b01011100, // lowercase o
        0x03,
        vol_tens,
        0x04,
        vol_ones,
        0x10,
        0x00,
    };

    data[5] = data[5] < 10 ? seven_segment_digits[data[5]] : 0b00010000;
    data[7] = data[7] < 10 ? seven_segment_digits[data[7]] : 0b00010000;
    uart_write_bytes(UART_NUM_1, (const char*)data, 10);
    vTaskDelay(50 / portTICK_PERIOD_MS);
}


void display_task(void *arg) {
    while (1) {
        uint32_t notification = 0;
        uint64_t ticks = 0;
        switch (display_mode) {
            case DISPLAY_MODE_CLOCK:
                send_time_to_display();
                xTaskNotifyWait(0, 0, &notification, 5000 / portTICK_PERIOD_MS);
            break;
            case DISPLAY_MODE_VOLUME:
                send_volume_to_display();
                xTaskNotifyWait(0, 0, &notification, 100 / portTICK_PERIOD_MS);
                ticks = xTaskGetTickCount();
                if (notification == DISPLAY_MODE_VOLUME && (ticks - last_vol_change) > (2000 / portTICK_PERIOD_MS)) {
                    display_mode = DISPLAY_MODE_CLOCK;
                }
            break;
            case DISPLAY_MODE_BOOT:
                send_boot_anim_phase_to_display();
                xTaskNotifyWait(0, 0, &notification, 500 / portTICK_PERIOD_MS);
            break;
            default:
                xTaskNotifyWait(0, 0, &notification, 1000 / portTICK_PERIOD_MS);
            break;
        }
    }
}

void set_display_mode(uint8_t mode) {
    if (mode == display_mode) {
        return;
    }
    ESP_LOGI(TAG, "Display mode set to = %x", mode);
    display_mode = mode;
    xTaskNotify(display_task_h, mode, eSetValueWithOverwrite);
}

void start_display_task() {
    xTaskCreate(display_task, "display_task", 4096, NULL, 7, &display_task_h);
}