#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "wifi_manager.h"
#include "captive_portal.h"
#include "led_control.h"

void app_main(void) {
    captive_portal_start();
    // After WiFi setup, start web server in STA mode
    // TODO: Detect WiFi connection and call captive_portal_webserver_start()
    led_control_init();
    while (1) {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}
