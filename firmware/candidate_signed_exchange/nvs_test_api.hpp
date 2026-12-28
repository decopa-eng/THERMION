#pragma once
// Native qualification declarations only. The target uses the real SDK
// nvs.h, and no synthetic storage is linked into the ESP image.
#if defined(ESP_PLATFORM) || !defined(THERMION_TEST_NVS)
#error "Native NVS lifecycle test interface only"
#endif
#include <cstddef>
#include <cstdint>
using nvs_handle_t=std::uint32_t;
using esp_err_t=int;
inline constexpr esp_err_t ESP_OK=0;
inline constexpr esp_err_t ESP_ERR_NVS_NOT_FOUND=0x1102;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
esp_err_t nvs_open_from_partition(char const*,char const*,nvs_open_mode_t,nvs_handle_t*);
void nvs_close(nvs_handle_t);
esp_err_t nvs_get_blob(nvs_handle_t,char const*,void*,std::size_t*);
esp_err_t nvs_set_blob(nvs_handle_t,char const*,void const*,std::size_t);
esp_err_t nvs_commit(nvs_handle_t);
