#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "esp_log.h"

#include "esp_wifi.h"

#define HTTP_PORT 80
#define HTTP_MAX_REQ_SIZE 1024
static const char *TAG = "http_custom";

// Simple HTTP response for captive portal
static const char *setup_page =
    "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n"
    "<html><body><h2>ESP32 WiFi & Config Setup</h2>"
    "<form method='POST' action='/wifi'>"
    "<label>SSID:</label><input name='ssid'><br>"
    "<label>Password:</label><input name='password' type='password'><br>"
    "<input type='submit' value='Connect'></form>"
    "<hr>"
    "<form method='POST' action='/config'>"
    "<label>LED Count:</label><input name='led_count' type='number' value='30'><br>"
    "<label>Enable Multicast:</label><input name='multicast' type='checkbox'><br>"
    "<label>Multicast IP:</label><input name='mcast_ip' value='239.255.0.1'><br>"
    "<label>Port:</label><input name='port' type='number' value='7777'><br>"
    "<input type='submit' value='Save Config'></form>"
    "</body></html>";

void http_custom_server_start() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        ESP_LOGE(TAG, "Failed to create HTTP socket");
        return;
    }
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(HTTP_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Failed to bind HTTP socket");
        close(sock);
        return;
    }
    listen(sock, 4);
    ESP_LOGI(TAG, "Custom HTTP server started");
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);
        int csock = accept(sock, (struct sockaddr *)&client_addr, &addrlen);
        if (csock < 0) continue;
        char req[HTTP_MAX_REQ_SIZE] = {0};
        int len = recv(csock, req, sizeof(req)-1, 0);
        if (len > 0) {
            // Check for WiFi POST
            if (strstr(req, "POST /wifi")) {
                // Find start of body
                char *body = strstr(req, "\r\n\r\n");
                if (body) {
                    body += 4;
                    char ssid[64] = {0}, password[64] = {0};
                    char *ssid_ptr = strstr(body, "ssid=");
                    char *pass_ptr = strstr(body, "password=");
                    if (ssid_ptr && pass_ptr) {
                        sscanf(ssid_ptr, "ssid=%63[^&]", ssid);
                        sscanf(pass_ptr, "password=%63[^&]", password);
                        ESP_LOGI(TAG, "Received WiFi credentials: SSID=%s, Password=%s", ssid, password);
                        // Connect to WiFi using ESP-IDF APIs
                        wifi_config_t sta_config = {0};
                        strncpy((char *)sta_config.sta.ssid, ssid, sizeof(sta_config.sta.ssid));
                        strncpy((char *)sta_config.sta.password, password, sizeof(sta_config.sta.password));
                        esp_wifi_set_mode(WIFI_MODE_STA);
                        esp_wifi_set_config(WIFI_IF_STA, &sta_config);
                        esp_wifi_disconnect();
                        esp_wifi_connect();
                        const char *resp = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n"
                            "<html><body><h2>Connecting to WiFi...</h2></body></html>";
                        send(csock, resp, strlen(resp), 0);
                        close(csock);
                        continue;
                    }
                }
            }
            // Always serve setup page for any other request
            send(csock, setup_page, strlen(setup_page), 0);
        }
        close(csock);
    }
}
