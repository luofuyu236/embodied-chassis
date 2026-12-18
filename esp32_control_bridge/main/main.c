/**
 * ESP32-S3 control-board screen bridge
 *
 * CN35 (USART2, DGUS/VGUS, 9600 8N1) <-> ESP32-S3 UART1
 *
 *   ESP32 GPIO17 (TX) -> CN35 RX
 *   ESP32 GPIO18 (RX) <- CN35 TX
 *   ESP32 GND         -> CN35 GND
 *   Do NOT connect CN35 5V; power the ESP32 from USB.
 *
 * BOOT button (GPIO0) is reserved for flashing.
 * A separate momentary button from GPIO12 to GND toggles FOLLOW / MANUAL
 * (internal pull-up, active low). Long press > 1.2 s sends gear D + speed high.
 * On boot the bridge sends FOLLOW once, then waits for button presses.
 *
 * DGUS touch frame: A5 5A <LEN> 83 <ADDR_HI> <ADDR_LO> <COUNT> <DATA_HI> <DATA_LO>
 *   COUNT = number of 16-bit words (1). LEN counts from CMD: 1+2+1+2 = 6.
 *   mode 0x05A1: MANUAL 0x0010, FOLLOW 0x0002
 *   gear 0x05E1: D 0x0001
 *   speed 0x05C1: high 0x0001
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"

static const char *TAG = "bridge";

// Bench-test helper: after boot, send gear D once to clear the control
// board's source-lost latch (manual 4.5). Set to 0 for normal use.
#define TEST_AUTO_GEAR_D 0

// Bench-test helper: send MANUAL then FOLLOW after boot to force a mode
// transition, so the control board emits its TYPE=0x02 follow-ready frame.
// Set to 0 for normal use.
#define TEST_MANUAL_THEN_FOLLOW 1

// Bench-test helper: send MANUAL then gear D (no FOLLOW). Used with the
// vehicle-enable switch open (ven=0) so the screen gear key is accepted.
#define TEST_GEAR_D_ONLY 0

#define SCREEN_UART      UART_NUM_1
#define SCREEN_TX_PIN    GPIO_NUM_17
#define SCREEN_RX_PIN    GPIO_NUM_18
#define SCREEN_BAUD      9600
#define MODE_BTN_PIN     GPIO_NUM_12

static const uint8_t FRAME_FOLLOW[] = {0xA5, 0x5A, 0x06, 0x83, 0x05, 0xA1, 0x01, 0x00, 0x02};
static const uint8_t FRAME_MANUAL[] = {0xA5, 0x5A, 0x06, 0x83, 0x05, 0xA1, 0x01, 0x00, 0x10};
static const uint8_t FRAME_GEAR_D[] = {0xA5, 0x5A, 0x06, 0x83, 0x05, 0xE1, 0x01, 0x00, 0x01};
static const uint8_t FRAME_SPEED_HIGH[] = {0xA5, 0x5A, 0x06, 0x83, 0x05, 0xC1, 0x01, 0x00, 0x01};

static volatile bool s_follow = false;

static void send_frame(const uint8_t *frame, size_t len)
{
    for (int i = 0; i < 5; i++) {
        uart_write_bytes(SCREEN_UART, frame, len);
        uart_wait_tx_done(SCREEN_UART, pdMS_TO_TICKS(50));
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void set_mode(bool follow)
{
    s_follow = follow;
    send_frame(follow ? FRAME_FOLLOW : FRAME_MANUAL,
               follow ? sizeof(FRAME_FOLLOW) : sizeof(FRAME_MANUAL));
    ESP_LOGI(TAG, "sent %s", follow ? "FOLLOW" : "MANUAL");
}

static void send_gear_d_speed_high(void)
{
    send_frame(FRAME_GEAR_D, sizeof(FRAME_GEAR_D));
    send_frame(FRAME_SPEED_HIGH, sizeof(FRAME_SPEED_HIGH));
    ESP_LOGI(TAG, "sent GEAR D + SPEED HIGH");
}

static void uart_init(void)
{
    uart_config_t cfg = {
        .baud_rate = SCREEN_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_param_config(SCREEN_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(SCREEN_UART, SCREEN_TX_PIN, SCREEN_RX_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(SCREEN_UART, 1024, 0, 0, NULL, 0));
}

static void button_task(void *arg)
{
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << MODE_BTN_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));

    int last = 1;
    while (1) {
        int level = gpio_get_level(MODE_BTN_PIN);
        if (last == 1 && level == 0) {
            TickType_t pressed_at = xTaskGetTickCount();
            vTaskDelay(pdMS_TO_TICKS(40));
            if (gpio_get_level(MODE_BTN_PIN) == 0) {
                bool long_press = false;
                while (gpio_get_level(MODE_BTN_PIN) == 0) {
                    if ((xTaskGetTickCount() - pressed_at) >= pdMS_TO_TICKS(1200)) {
                        long_press = true;
                        break;
                    }
                    vTaskDelay(pdMS_TO_TICKS(20));
                }
                if (long_press) {
                    send_gear_d_speed_high();
                } else {
                    set_mode(!s_follow);
                }
                while (gpio_get_level(MODE_BTN_PIN) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(20));
                }
            }
        }
        last = level;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void rx_task(void *arg)
{
    uint8_t buf[128];
    while (1) {
        int n = uart_read_bytes(SCREEN_UART, buf, sizeof(buf), pdMS_TO_TICKS(200));
        if (n > 0) {
            char hex[3 * sizeof(buf) + 1];
            int p = 0;
            for (int i = 0; i < n && p < (int)sizeof(hex) - 4; i++) {
                p += snprintf(hex + p, sizeof(hex) - p, "%02X ", buf[i]);
            }
            hex[p] = '\0';
            ESP_LOGI(TAG, "screen->esp %d: %s", n, hex);
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "control-board screen bridge starting");
    uart_init();
    xTaskCreate(button_task, "mode_btn", 3072, NULL, 10, NULL);
    xTaskCreate(rx_task, "screen_rx", 3072, NULL, 5, NULL);

    vTaskDelay(pdMS_TO_TICKS(1000));
#if TEST_GEAR_D_ONLY
    set_mode(false);              // stay in MANUAL; gear D is set separately
    vTaskDelay(pdMS_TO_TICKS(1500));
    for (int i = 0; i < 5; i++) {
        send_frame(FRAME_GEAR_D, sizeof(FRAME_GEAR_D));
        ESP_LOGI(TAG, "sent GEAR D (%d/5)", i + 1);
        vTaskDelay(pdMS_TO_TICKS(1200));
    }
#elif TEST_MANUAL_THEN_FOLLOW
    set_mode(false);              // MANUAL first, then FOLLOW
    vTaskDelay(pdMS_TO_TICKS(2000));
    set_mode(true);
#else
    set_mode(true);  // default FOLLOW; press BOOT to switch to MANUAL
#endif

#if TEST_AUTO_GEAR_D
    // Give the host 0x10 stream time to start, then engage D to clear the
    // source-lost latch. Send gear D only: the control board's app polls one
    // screen event per second, so a following speed frame would overwrite it.
    for (int i = 0; i < 10; i++) {
        vTaskDelay(pdMS_TO_TICKS(1200));
        send_frame(FRAME_GEAR_D, sizeof(FRAME_GEAR_D));
        ESP_LOGI(TAG, "sent GEAR D (%d/10)", i + 1);
    }
#endif
}
