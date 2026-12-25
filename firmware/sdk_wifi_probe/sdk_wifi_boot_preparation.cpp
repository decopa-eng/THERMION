#include "sdk_wifi_boot_preparation.hpp"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
namespace thm {
namespace {
constinit bool claimed=false;
constinit portMUX_TYPE claim_lock=portMUX_INITIALIZER_UNLOCKED;
bool claim_once() noexcept {
    portENTER_CRITICAL(&claim_lock);
    bool const available=!claimed;
    claimed=true;
    portEXIT_CRITICAL(&claim_lock);
    return available;
}
}
WifiBootResult SdkWifiBootPreparation::prepare(bool exclusive_boot_owner) noexcept {
    if(result_!=WifiBootResult::fresh)return result_;
    if(!exclusive_boot_owner)return result_=WifiBootResult::denied;
    if(!claim_once())return result_=WifiBootResult::already_claimed;
    // The one-shot claim is consumed even if initialization fails.
    // SDK calls are outside the critical section and may allocate/block.
    result_=WifiBootResult::netif_init_failed;
    if(esp_netif_init()!=ESP_OK)return result_;
    result_=WifiBootResult::loop_failed;
    if(esp_event_loop_create_default()!=ESP_OK)return result_;
    result_=WifiBootResult::driver_failed;
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable=0;
    if(esp_wifi_init(&init)!=ESP_OK)return result_;
    result_=WifiBootResult::storage_failed;
    if(esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK)return result_;
    result_=WifiBootResult::mode_failed;
    if(esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK)return result_;
    // Do not call the convenience helper: its error paths assert/abort.
    // The official attach operation may publish its netif globally before
    // failing. Never destroy or reattempt an ambiguously attached object.
    result_=WifiBootResult::allocation_failed;
    esp_netif_config_t config=ESP_NETIF_DEFAULT_WIFI_STA();
    netif_=esp_netif_new(&config);
    if(!netif_)return result_;
    result_=WifiBootResult::attach_failed;
    if(esp_netif_attach_wifi_station(netif_)!=ESP_OK)return result_;
    result_=WifiBootResult::handlers_failed;
    if(esp_wifi_set_default_wifi_sta_handlers()!=ESP_OK)return result_;
    return result_=WifiBootResult::prepared;
}
}
