cmake_minimum_required(VERSION 3.25)
project(thermion_host_foundation LANGUAGES CXX)
if(CMAKE_CROSSCOMPILING)
  message(FATAL_ERROR "Host foundation is not a target or deployable firmware")
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(THM_SANITIZERS "Host-only sanitizers" OFF)
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  message(FATAL_ERROR "Host fixture requires GNU or Clang C++23")
endif()
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror)
if(THM_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
add_library(thm_contracts INTERFACE)
target_include_directories(thm_contracts INTERFACE components/thm_contracts/include)
add_library(thm_platform INTERFACE)
target_include_directories(thm_platform INTERFACE components/thm_platform/include)
target_link_libraries(thm_platform INTERFACE thm_contracts)
add_library(thm_runtime STATIC components/thm_runtime/runtime.cpp)
target_include_directories(thm_runtime PUBLIC components/thm_runtime/include)
target_link_libraries(thm_runtime PUBLIC thm_contracts PRIVATE thm_platform)
add_library(thm_foundation STATIC components/thm_app/foundation.cpp)
target_include_directories(thm_foundation PUBLIC components/thm_app/include)
target_link_libraries(thm_foundation PRIVATE thm_contracts thm_platform thm_runtime)
add_executable(thm_app components/thm_app/main.cpp)
target_link_libraries(thm_app PRIVATE thm_foundation)
enable_testing()
add_executable(thm_runtime_tests tests/runtime_tests.cpp)
target_link_libraries(thm_runtime_tests PRIVATE thm_runtime thm_platform)
add_test(NAME host_runtime_contracts COMMAND thm_runtime_tests)
add_test(NAME host_composition_smoke COMMAND thm_app)

# WF-06 staged synthetic sensor tests; no target or production binding.
add_library(thm_sensor STATIC components/thm_sensor/mock_sensor.cpp)
target_include_directories(thm_sensor PUBLIC components/thm_sensor/include)
target_link_libraries(thm_sensor PUBLIC thm_contracts)
add_executable(thm_sensor_tests tests/sensor_tests.cpp)
target_link_libraries(thm_sensor_tests PRIVATE thm_sensor)
add_test(NAME host_sensor_contracts COMMAND thm_sensor_tests)

# WF-07 inhibit-only observer; no target backend or permit.
add_library(thm_safety STATIC components/thm_safety/mock_safety.cpp)
target_include_directories(thm_safety PUBLIC components/thm_safety/include)
target_link_libraries(thm_safety PUBLIC thm_contracts)
add_executable(thm_safety_tests tests/safety_tests.cpp)
target_link_libraries(thm_safety_tests PRIVATE thm_safety thm_sensor)
add_test(NAME host_safety_contracts COMMAND thm_safety_tests)

# WF-07 output boundary denial witness; no actuator implementation.
add_library(thm_output_gate STATIC components/thm_output_gate/mock_output_gate.cpp)
target_include_directories(thm_output_gate PUBLIC components/thm_output_gate/include)
target_link_libraries(thm_output_gate PUBLIC thm_contracts)
add_executable(thm_gate_tests tests/gate_tests.cpp)
target_link_libraries(thm_gate_tests PRIVATE thm_output_gate thm_platform)
add_test(NAME host_output_gate_contracts COMMAND thm_gate_tests)

# WF-07 serialized end-to-end host fixture, not the target composition root.
add_executable(thm_chain_tests tests/chain_tests.cpp)
target_link_libraries(thm_chain_tests PRIVATE thm_sensor thm_safety thm_output_gate thm_platform)
add_test(NAME host_sensor_safety_gate_chain COMMAND thm_chain_tests)

# WF-08 bounded synthetic intent owner; no physical mode or permit.
add_library(thm_modes STATIC components/thm_modes/mock_modes.cpp)
target_include_directories(thm_modes PUBLIC components/thm_modes/include)
target_link_libraries(thm_modes PUBLIC thm_contracts)
add_executable(thm_mode_tests tests/mode_tests.cpp)
target_link_libraries(thm_mode_tests PRIVATE thm_modes)
add_test(NAME host_mode_intent_contracts COMMAND thm_mode_tests)

# WF-08 actual mock mode owner composed with the existing host safety chain.
add_executable(thm_mode_chain_tests tests/mode_chain_tests.cpp)
target_link_libraries(thm_mode_chain_tests PRIVATE thm_modes thm_sensor thm_safety thm_output_gate thm_platform thm_regulation)
add_test(NAME host_mode_safety_gate_chain COMMAND thm_mode_chain_tests)

# WF-08 bounded dimensionless arithmetic witness; not a thermal controller.
add_library(thm_regulation STATIC components/thm_regulation/mock_regulation.cpp)
target_include_directories(thm_regulation PUBLIC components/thm_regulation/include)
target_link_libraries(thm_regulation PUBLIC thm_contracts)
add_executable(thm_regulation_tests tests/regulation_tests.cpp)
target_link_libraries(thm_regulation_tests PRIVATE thm_regulation)
add_test(NAME host_regulation_numeric_contracts COMMAND thm_regulation_tests)

# WF-08 independent diagnostic intent models, no target or actuator backend.
add_library(thm_heater STATIC components/thm_heater/mock_heater.cpp)
target_include_directories(thm_heater PUBLIC components/thm_heater/include)
target_link_libraries(thm_heater PUBLIC thm_contracts)
add_library(thm_fan STATIC components/thm_fan/mock_fan.cpp)
target_include_directories(thm_fan PUBLIC components/thm_fan/include)
target_link_libraries(thm_fan PUBLIC thm_contracts)
add_executable(thm_thermal_intent_tests tests/thermal_intent_tests.cpp)
target_link_libraries(thm_thermal_intent_tests PRIVATE thm_heater thm_fan)
add_test(NAME host_thermal_intent_contracts COMMAND thm_thermal_intent_tests)
target_link_libraries(thm_mode_chain_tests PRIVATE thm_heater thm_fan)

# WF-09 host preference owner; storage provider is a test fixture only.
add_library(thm_config STATIC components/thm_config/mock_config.cpp)
target_include_directories(thm_config PUBLIC components/thm_config/include)
target_link_libraries(thm_config PUBLIC thm_contracts)
add_executable(thm_config_tests tests/config_tests.cpp)
target_link_libraries(thm_config_tests PRIVATE thm_config)
add_test(NAME host_config_transactions COMMAND thm_config_tests)

# WF-09 separate append-only fault record and restore-only safety lane.
target_sources(thm_config PRIVATE components/thm_config/mock_fault_journal.cpp)
add_executable(thm_fault_journal_tests tests/fault_journal_tests.cpp)
target_link_libraries(thm_fault_journal_tests PRIVATE thm_config thm_safety thm_sensor)
add_test(NAME host_fault_record_restore COMMAND thm_fault_journal_tests)

# WF-13 passive bounded diagnostic witness.
add_library(thm_diagnostics STATIC components/thm_diagnostics/mock_diagnostics.cpp)
target_include_directories(thm_diagnostics PUBLIC components/thm_diagnostics/include)
target_link_libraries(thm_diagnostics PUBLIC thm_contracts)
add_executable(thm_diagnostic_tests tests/diagnostic_tests.cpp)
target_link_libraries(thm_diagnostic_tests PRIVATE thm_diagnostics thm_platform thm_safety thm_sensor)
add_test(NAME host_diagnostic_observation COMMAND thm_diagnostic_tests)

# WF-08 host local input and bounded read-only display projection.
add_library(thm_local_ui STATIC components/thm_local_ui/mock_local_ui.cpp)
target_include_directories(thm_local_ui PUBLIC components/thm_local_ui/include)
target_link_libraries(thm_local_ui PUBLIC thm_contracts)
add_executable(thm_local_ui_tests tests/local_ui_tests.cpp)
target_link_libraries(thm_local_ui_tests PRIVATE thm_local_ui thm_modes thm_diagnostics thm_platform)
add_test(NAME host_local_ui_intent_projection COMMAND thm_local_ui_tests)

# All admitted host modules in one explicit test-only executable.
add_executable(thm_full_host_tests tests/full_host_tests.cpp)
target_link_libraries(thm_full_host_tests PRIVATE thm_foundation thm_platform thm_runtime
    thm_sensor thm_safety thm_output_gate thm_modes thm_regulation thm_heater thm_fan
    thm_config thm_diagnostics thm_local_ui)
target_link_options(thm_full_host_tests PRIVATE "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/full_host.map")
add_test(NAME host_full_non_actuating_composition COMMAND thm_full_host_tests)
