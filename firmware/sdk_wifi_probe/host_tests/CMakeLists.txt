cmake_minimum_required(VERSION 3.25)
project(thermion_sdk_adapter_host_tests LANGUAGES CXX)
if(CMAKE_CROSSCOMPILING)
  message(FATAL_ERROR "Host SDK doubles must never enter target builds")
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
option(THM_SANITIZERS "Host only" OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror)
if(THM_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
add_executable(thm_sdk_adapter_tests adapter_tests.cpp fake_sdk.cpp
  ../sdk_wifi_inbox.cpp ../sdk_wifi_registration.cpp ../sdk_wifi_drain_probe.cpp
  ../sdk_wifi_health.cpp ../sdk_wifi_stop_probe.cpp ../sdk_wifi_teardown.cpp)
target_include_directories(thm_sdk_adapter_tests PRIVATE fake .. ../../network_mock/components/thm_wifi/include)
enable_testing()
add_test(NAME sdk_wifi_adapters COMMAND thm_sdk_adapter_tests)

# Each scenario has a fresh process, not a test-only reset of boot ownership.
add_executable(thm_sdk_boot_tests boot_tests.cpp ../sdk_wifi_boot_preparation.cpp)
target_include_directories(thm_sdk_boot_tests PRIVATE fake .. ../../network_mock/components/thm_wifi/include)
foreach(scenario RANGE 0 8)
  add_test(NAME sdk_wifi_boot_${scenario} COMMAND thm_sdk_boot_tests ${scenario})
endforeach()

add_executable(thm_sdk_binding_tests binding_tests.cpp fake_sdk.cpp
  ../sdk_wifi_boot_preparation.cpp ../sdk_wifi_prepared_session.cpp ../sdk_wifi_start_probe.cpp
  ../sdk_wifi_inbox.cpp ../sdk_wifi_registration.cpp ../sdk_wifi_drain_probe.cpp
  ../sdk_wifi_health.cpp ../sdk_wifi_stop_probe.cpp ../sdk_wifi_teardown.cpp)
target_include_directories(thm_sdk_binding_tests PRIVATE fake .. ../../network_mock/components/thm_wifi/include)
foreach(scenario RANGE 0 43)
  add_test(NAME sdk_wifi_binding_${scenario} COMMAND thm_sdk_binding_tests ${scenario})
endforeach()

add_executable(thm_sdk_resource_tests resource_tests.cpp ../sdk_resource_sample.cpp)
target_include_directories(thm_sdk_resource_tests PRIVATE fake ..)
add_test(NAME sdk_resource_sample COMMAND thm_sdk_resource_tests)

foreach(mode IN ITEMS disabled enabled)
  add_executable(thm_sdk_task_${mode}_tests task_tests.cpp ../sdk_task_sample.cpp)
  target_include_directories(thm_sdk_task_${mode}_tests PRIVATE fake ..)
  if(mode STREQUAL "enabled")
    target_compile_definitions(thm_sdk_task_${mode}_tests PRIVATE THM_TEST_TASK_STATS=1)
  endif()
  add_test(NAME sdk_task_${mode} COMMAND thm_sdk_task_${mode}_tests)
endforeach()

add_executable(thm_sdk_correlation_tests correlation_tests.cpp ../sdk_resource_correlation.cpp ../sdk_task_sample.cpp)
target_include_directories(thm_sdk_correlation_tests PRIVATE fake ..)
add_test(NAME sdk_resource_correlation COMMAND thm_sdk_correlation_tests)

add_executable(thm_sdk_capture_tests capture_tests.cpp ../sdk_resource_capture.cpp ../sdk_resource_correlation.cpp ../sdk_task_sample.cpp)
target_include_directories(thm_sdk_capture_tests PRIVATE fake ..)
add_test(NAME sdk_resource_capture COMMAND thm_sdk_capture_tests)

foreach(mode IN ITEMS disabled enabled)
  add_executable(thm_sdk_session_${mode}_tests session_tests.cpp ../sdk_resource_session.cpp
    ../sdk_resource_capture.cpp ../sdk_resource_correlation.cpp ../sdk_task_sample.cpp)
  target_include_directories(thm_sdk_session_${mode}_tests PRIVATE fake ..)
  if(mode STREQUAL "enabled")
    target_sources(thm_sdk_session_${mode}_tests PRIVATE ../sdk_resource_sample.cpp)
    target_compile_definitions(thm_sdk_session_${mode}_tests PRIVATE THM_TEST_TASK_STATS=1)
  endif()
  add_test(NAME sdk_resource_session_${mode} COMMAND thm_sdk_session_${mode}_tests)
endforeach()

add_executable(thm_sdk_wifi_diagnostic_tests wifi_diagnostic_tests.cpp fake_sdk.cpp
  ../sdk_wifi_diagnostic_source.cpp ../sdk_resource_session.cpp ../sdk_resource_capture.cpp
  ../sdk_resource_correlation.cpp ../sdk_task_sample.cpp ../sdk_resource_sample.cpp
  ../sdk_wifi_boot_preparation.cpp ../sdk_wifi_prepared_session.cpp ../sdk_wifi_start_probe.cpp
  ../sdk_wifi_inbox.cpp ../sdk_wifi_registration.cpp ../sdk_wifi_drain_probe.cpp
  ../sdk_wifi_health.cpp ../sdk_wifi_stop_probe.cpp ../sdk_wifi_teardown.cpp)
target_include_directories(thm_sdk_wifi_diagnostic_tests PRIVATE fake .. ../../network_mock/components/thm_wifi/include)
target_compile_definitions(thm_sdk_wifi_diagnostic_tests PRIVATE THM_TEST_TASK_STATS=1)
foreach(scenario RANGE 0 19)
  add_test(NAME sdk_wifi_diagnostic_${scenario} COMMAND thm_sdk_wifi_diagnostic_tests ${scenario})
endforeach()
