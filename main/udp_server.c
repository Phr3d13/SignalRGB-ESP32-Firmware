#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "lwip/sockets.h"
#include "led_control.h"

#define UDP_PORT 7777
static const char *TAG = "udp_server";

void udp_server_task(void *pvParameters) {
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(UDP_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    ESP_LOGI(TAG, "UDP server listening on port %d", UDP_PORT);
    while (1) {
        char rx_buffer[128];
        struct sockaddr_in source_addr;
        socklen_t socklen = sizeof(source_addr);
        int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0,
                           (struct sockaddr *)&source_addr, &socklen);
        if (len > 0) {
            // Check for HTTP server control commands
            if (strncmp(rx_buffer, "HTTP_ON", 7) == 0) {
                extern void captive_portal_webserver_start();
                captive_portal_webserver_start();
                ESP_LOGI(TAG, "HTTP server started via UDP command");
            } else if (strncmp(rx_buffer, "HTTP_OFF", 8) == 0) {
                // Stopping httpd server is more complex; stub for now
                ESP_LOGI(TAG, "HTTP server stop requested via UDP command (not implemented)");
            } else {
                // Pass raw RGB data to LED control
                led_control_update((const uint8_t *)rx_buffer, len);
            }
        }
        }
    }
}

void udp_server_start() {
    xTaskCreate(udp_server_task, "udp_server", 4096, NULL, 5, NULL);
}
