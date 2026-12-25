#pragma once
#include <cstddef>
#include <cstdint>
using esp_err_t=int;
inline constexpr esp_err_t ESP_OK=0, ESP_FAIL=-1;
using esp_event_base_t=char const*;
using esp_event_handler_instance_t=void*;
using esp_event_handler_t=void(*)(void*,esp_event_base_t,std::int32_t,void*);
inline constexpr std::int32_t ESP_EVENT_ANY_ID=-1;
#define ESP_EVENT_DEFINE_BASE(name) esp_event_base_t const name = #name
extern "C" {
esp_err_t esp_event_loop_create_default();
esp_err_t esp_event_handler_instance_register(esp_event_base_t,std::int32_t,esp_event_handler_t,void*,esp_event_handler_instance_t*);
esp_err_t esp_event_handler_instance_unregister(esp_event_base_t,std::int32_t,esp_event_handler_instance_t);
esp_err_t esp_event_post(esp_event_base_t,std::int32_t,void const*,std::size_t,std::uint32_t);
}
