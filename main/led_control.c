#include "led_control.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"

#define LED_STRIP_LENGTH 30

#define RMT_TX_GPIO 18

static const char *TAG = "led_control";

static rmt_channel_handle_t tx_channel = NULL;

void led_control_init() {
    rmt_tx_channel_config_t tx_config = {
        .gpio_num = RMT_TX_GPIO,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10000000, // 10MHz resolution
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
        .flags = {
            .invert_out = 0,
            .with_dma = 0,
        },
    };
    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_config, &tx_channel));
    ESP_ERROR_CHECK(rmt_enable(tx_channel));
    ESP_LOGI(TAG, "LED control initialized with new RMT TX API.");
}

void led_control_update(const uint8_t *rgb_data, int len) {
    // WS2812B timing: 1.25us per bit, T0H=0.4us, T1H=0.8us
    // RMT at 10MHz: 1 tick = 0.1us
    const int bits_per_led = 24;
    int led_count = len / 3;
    rmt_symbol_word_t symbols[LED_STRIP_LENGTH * bits_per_led];
    int symbol_idx = 0;
    for (int i = 0; i < led_count; ++i) {
        uint8_t r = rgb_data[i * 3];
        uint8_t g = rgb_data[i * 3 + 1];
        uint8_t b = rgb_data[i * 3 + 2];
        // WS2812B expects GRB order
        uint8_t grb[3] = {g, r, b};
        for (int j = 0; j < 3; ++j) {
            for (int bit = 7; bit >= 0; --bit) {
                if (grb[j] & (1 << bit)) {
                    // '1' bit: T1H=0.8us high, T1L=0.45us low
                    symbols[symbol_idx].duration0 = 8; // 0.8us
                    symbols[symbol_idx].level0 = 1;
                    symbols[symbol_idx].duration1 = 5; // 0.5us
                    symbols[symbol_idx].level1 = 0;
                } else {
                    // '0' bit: T0H=0.4us high, T0L=0.85us low
                    symbols[symbol_idx].duration0 = 4; // 0.4us
                    symbols[symbol_idx].level0 = 1;
                    symbols[symbol_idx].duration1 = 9; // 0.9us
                    symbols[symbol_idx].level1 = 0;
                }
                symbol_idx++;
            }
        }
    }
    rmt_transmit_config_t tx_cfg = {
        .loop_count = 0,
    };
    ESP_ERROR_CHECK(rmt_transmit(tx_channel, NULL, symbols, symbol_idx, &tx_cfg));
    ESP_LOGI(TAG, "WS2812B LEDs updated (%d LEDs)", led_count);
}
