#include "signalrgb_protocol.h"
#include "led_control.h"
#include "esp_log.h"

static const char *TAG = "signalrgb";

void signalrgb_handle_packet(const uint8_t *data, int len) {
    ESP_LOGI(TAG, "SignalRGB packet received, len=%d", len);
    // TODO: Parse SignalRGB protocol and update LEDs
    // Example: For now, just log the first few bytes
    for (int i = 0; i < len && i < 8; ++i) {
        ESP_LOGI(TAG, "Byte %d: %02X", i, data[i]);
    }
    // led_control_update(data, len); // Implement this for actual LED update
}
