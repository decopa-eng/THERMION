#include "sdk_wifi_boot_preparation.hpp"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include <cstdio>
#include <cstdlib>
#include <type_traits>
namespace {
unsigned fail_at{},calls{},checks{},failures{};
unsigned lock_depth{};
esp_netif_t netif{7};
void check(bool good,char const* what){++checks;if(!good){++failures;std::printf("FAIL %s\n",what);}}
bool step(unsigned expected){if(lock_depth||++calls!=expected)std::abort();return calls!=fail_at;}
}
void fake_enter(portMUX_TYPE* lock){if(lock->held||lock_depth)std::abort();lock->held=true;++lock_depth;}
void fake_exit(portMUX_TYPE* lock){if(!lock->held||lock_depth!=1)std::abort();lock->held=false;--lock_depth;}
extern "C" esp_err_t esp_netif_init(){return step(1)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_event_loop_create_default(){return step(2)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_init(wifi_init_config_t const* config){
    if(!config||config->nvs_enable!=0)std::abort();
    return step(3)?ESP_OK:ESP_FAIL;
}
extern "C" esp_err_t esp_wifi_set_storage(wifi_storage_t storage){if(storage!=WIFI_STORAGE_RAM)std::abort();return step(4)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_set_mode(wifi_mode_t mode){if(mode!=WIFI_MODE_STA)std::abort();return step(5)?ESP_OK:ESP_FAIL;}
extern "C" esp_netif_t* esp_netif_new(esp_netif_config_t const* config){if(!config)std::abort();return step(6)?&netif:nullptr;}
extern "C" esp_err_t esp_netif_attach_wifi_station(esp_netif_t* n){if(n!=&netif)std::abort();return step(7)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_set_default_wifi_sta_handlers(){return step(8)?ESP_OK:ESP_FAIL;}
int main(int argc,char** argv){
    using namespace thm;
    using R=WifiBootResult;
    static_assert(!std::is_copy_constructible_v<SdkWifiBootPreparation>);
    if(argc!=2)return 2;
    char* end=nullptr;auto value=std::strtoul(argv[1],&end,10);
    if(!end||*end||value>8)return 2;
    fail_at=static_cast<unsigned>(value);
    constexpr R expected[]{R::prepared,R::netif_init_failed,R::loop_failed,R::driver_failed,
        R::storage_failed,R::mode_failed,R::allocation_failed,R::attach_failed,R::handlers_failed};
    SdkWifiBootPreparation denied,owner,second;
    check(denied.prepare(false)==R::denied&&calls==0&&denied.prepared_netif()==nullptr,"unauthorized no SDK call");
    check(denied.prepare(true)==R::denied&&calls==0,"denied object cannot rearm");
    check(owner.result()==R::fresh&&owner.prepared_netif()==nullptr,"before preparation");
    check(owner.prepare(true)==expected[fail_at],"exact failure or preparation");
    check(calls==(fail_at?fail_at:8U),"short circuit exact operation count");
    check(owner.prepared_netif()==(fail_at?nullptr:&netif),"no partial netif publication");
    auto const count=calls;
    check(owner.prepare(true)==expected[fail_at]&&calls==count,"no retry even after success");
    check(second.prepare(true)==R::already_claimed&&second.prepared_netif()==nullptr&&calls==count,"boot lifetime exclusive claim");
    check(lock_depth==0,"balanced critical section");
    std::printf("THERMION_SDK_BOOT_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
