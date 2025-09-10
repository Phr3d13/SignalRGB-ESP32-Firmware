#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "captive_portal.h"
#include "http_custom_server.h"
#include "dns_hijack.h"
void captive_portal_start() {
	ESP_LOGI("captive_portal", "Starting captive portal AP...");
	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	ESP_ERROR_CHECK(ret);
	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());
	esp_netif_create_default_wifi_ap();
	wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
	ESP_ERROR_CHECK(esp_wifi_init(&cfg));
	ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
	wifi_config_t ap_config = {
		.ap = {
			.ssid = "ESP32_Setup",
			.ssid_len = 12,
			.channel = 1,
			.max_connection = 4,
			.authmode = WIFI_AUTH_OPEN,
		},
	};
	ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_config));
	ESP_ERROR_CHECK(esp_wifi_start());
	ESP_LOGI("captive_portal", "AP started. SSID: ESP32_Setup");
	// Start custom HTTP server and DNS hijack
	http_custom_server_start();
	dns_hijack_start("192.168.4.1");
}

#include "http_custom_server.h"
#include "dns_hijack.h"
#include "captive_portal.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"


static const char *TAG = "captive_portal";

