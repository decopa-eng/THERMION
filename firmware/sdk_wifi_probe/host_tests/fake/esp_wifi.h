#pragma once
#include "esp_event.h"
extern esp_event_base_t const WIFI_EVENT;
enum { WIFI_EVENT_STA_START=2,WIFI_EVENT_STA_CONNECTED=4,WIFI_EVENT_STA_DISCONNECTED=5,WIFI_EVENT_STA_STOP=3,WIFI_EVENT_STA_AUTHMODE_CHANGE=6 };
enum wifi_mode_t { WIFI_MODE_NULL,WIFI_MODE_STA,WIFI_MODE_AP,WIFI_MODE_APSTA };
struct wifi_init_config_t { int nvs_enable; };
#define WIFI_INIT_CONFIG_DEFAULT() {1}
enum wifi_storage_t { WIFI_STORAGE_FLASH,WIFI_STORAGE_RAM };
extern "C" {
esp_err_t esp_wifi_init(wifi_init_config_t const*);
esp_err_t esp_wifi_set_storage(wifi_storage_t);
esp_err_t esp_wifi_set_mode(wifi_mode_t);
esp_err_t esp_wifi_get_mode(wifi_mode_t*);
esp_err_t esp_wifi_stop();
esp_err_t esp_wifi_start();
esp_err_t esp_wifi_sta_get_aid(std::uint16_t*);
}
