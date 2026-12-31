set(FW "${CMAKE_CURRENT_LIST_DIR}/../..")
if(THERMION_SELECTED_RUNTIME)
    set(ENTRY_SOURCES "selected_runtime.cpp" "sdk_async_preview_target_probe.cpp" "${FW}/sdk_wifi_probe/sdk_resource_sample.cpp"
        "${FW}/target_mock/components/thm_board/mock_board.cpp"
        "${FW}/target_mock/components/thm_hal/mock_hal.cpp"
        "${FW}/web_ui/web_asset.cpp" "${FW}/web_ui/web_response.cpp" "${FW}/web_ui/web_wire.cpp" "${FW}/web_ui/web_transfer.cpp")
    set(ENTRY_INCLUDES "${FW}/target_mock/components/thm_board/include"
        "${FW}/target_mock/components/thm_hal/include"
        "${FW}/web_ui/include")
else()
    set(ENTRY_SOURCES "entry.cpp" "candidate_update_fixture.cpp" "${FW}/candidate_signed_target/main/fixture.cpp")
endif()
idf_component_register(SRCS ${ENTRY_SOURCES} "web_worker_channel.cpp" "web_tcp_worker.cpp" "sdk_web_worker_task.cpp" "signed_http_exchange.cpp" "owned_loopback_exchange.cpp" "local_stream.cpp" "loopback_listener.cpp" "unverified_http_reply.cpp" "signed_reply_verifier.cpp" "signed_reply_server.cpp" "challenge_wire.cpp" "challenge_client.cpp" "challenge_tcp.cpp" "challenge_listener.cpp" "platform_entropy.cpp" "platform_clock.cpp" "station_network_events.cpp" "peer_provision.cpp" "blob_checkpoint.cpp" "durable_local_service.cpp" "candidate_application.cpp" "candidate_printer.cpp" "printer_http_exchange.cpp" "sdk_local_tls.cpp" "sodium_image_verifier.cpp" "nvs_local_storage.cpp" "nvs_wifi_profile.cpp" "station_trial_driver.cpp" "station_lifecycle.cpp" "sdk_station_application.cpp" "sdk_boot_observation.cpp" "nvs_installed_manifest.cpp" "nvs_boot_runtime.cpp" "leased_ota_stager.cpp" "sdk_ota_stager.cpp" "nvs_ota_selection_journal.cpp" "boot_confirmation.cpp"
    "${FW}/sdk_wifi_probe/sdk_wifi_boot_preparation.cpp"
    "${FW}/sdk_wifi_probe/sdk_wifi_start_probe.cpp"
    "${FW}/sdk_wifi_probe/sdk_wifi_stop_probe.cpp"
    "${FW}/sdk_wifi_probe/sdk_wifi_drain_probe.cpp"
    "${FW}/candidate_signed_target/main/sodium_signature_grant.cpp"
    "${FW}/software_candidate/components/thm_wifi/network_status_owner.cpp"
    "${FW}/software_candidate/components/thm_wifi/wifi_setup_owner.cpp"
    "${FW}/software_candidate/components/thm_mqtt/mqtt_message_reader.cpp"
    "${FW}/software_candidate/components/thm_http/http_api_wire.cpp"
    "${FW}/software_candidate/components/thm_http/http_response_reader.cpp"
    "${FW}/software_candidate/components/thm_config/maintenance_config_owner.cpp"
    "${FW}/software_candidate/components/thm_platform/boot_evidence_owner.cpp"
    "${FW}/software_candidate/components/thm_storage/flash_lease_owner.cpp"
    "${FW}/software_candidate/components/thm_storage/flash_completion_witness.cpp"
    "${FW}/software_candidate/components/thm_update/update_lease_session.cpp"
    "${FW}/software_candidate/components/thm_update/maintenance_session.cpp"
    "${FW}/software_candidate/components/thm_update/update_request_owner.cpp"
    "${FW}/software_candidate/components/thm_update/configured_update_owner.cpp"
    "${FW}/software_candidate/components/thm_printer_bambu/bambu_report_observation.cpp"
    "${FW}/software_candidate/components/thm_printer_klipper/moonraker_observation.cpp"
    "${FW}/software_candidate/components/thm_printer_prusa/prusalink_observation.cpp"
    "${FW}/software_candidate/components/thm_printer_snapmaker/snapmaker_status_observation.cpp"
    "${FW}/software_candidate/components/thm_printer_snapmaker/snapmaker_status_request.cpp"
    "${FW}/software_candidate/components/thm_mqtt/mqtt_api_wire.cpp"
    "${FW}/software_candidate/components/thm_websocket/websocket_api_wire.cpp"
    "${FW}/software_candidate/components/thm_api/api_wire_input.cpp"
    "${FW}/software_candidate/components/thm_web_ui/web_ui_proof.cpp"
    "${FW}/software_candidate/components/thm_http/api_eof_socket_ingress.cpp"
    "${FW}/software_candidate/components/thm_api/signed_http_socket_owner.cpp"
    "${FW}/software_candidate/components/thm_api/native_api_ingress.cpp"
    "${FW}/software_candidate/components/thm_api/signed_api_ingress.cpp"
    "${FW}/software_candidate/components/thm_modes/remote_stop_owner.cpp"
    "${FW}/software_candidate/components/thm_modes/maintenance_intent_owner.cpp"
    "${FW}/software_candidate/components/thm_safety/maintenance_admission_owner.cpp"
    "${FW}/software_candidate/components/thm_diagnostics/api_mode_status_owner.cpp"
    "${FW}/host/components/thm_modes/mock_modes.cpp"
    "${FW}/host/components/thm_sensor/mock_sensor.cpp"
    "${FW}/host/components/thm_safety/mock_safety.cpp"
    "${FW}/host/components/thm_fan/mock_fan.cpp"
    "${FW}/host/components/thm_heater/mock_heater.cpp"
    "${FW}/host/components/thm_regulation/mock_regulation.cpp"
    "${FW}/host/components/thm_output_gate/mock_output_gate.cpp"
    "${FW}/host/components/thm_diagnostics/mock_diagnostics.cpp"
    "${FW}/host/components/thm_local_ui/mock_local_ui.cpp"
    "${FW}/host/components/thm_config/mock_config.cpp"
    "${FW}/host/components/thm_config/mock_fault_journal.cpp"
    "${FW}/candidate_sodium/main/sodium_verifier.cpp"
    PRIV_INCLUDE_DIRS ${ENTRY_INCLUDES}
    "${FW}/sdk_wifi_probe"
    "${FW}/network_mock/components/thm_wifi/include"
    "${FW}/software_candidate/components/thm_contracts/include"
    "${FW}/software_candidate/components/thm_wifi/include"
    "${FW}/software_candidate/components/thm_http/include"
    "${FW}/software_candidate/components/thm_printer_bambu/include"
    "${FW}/software_candidate/components/thm_printer_klipper/include"
    "${FW}/software_candidate/components/thm_printer_prusa/include"
    "${FW}/software_candidate/components/thm_printer_snapmaker/include"
    "${FW}/../tools/offline"
    "${FW}/software_candidate/components/thm_api/include"
    "${FW}/software_candidate/components/thm_auth/include"
    "${FW}/software_candidate/components/thm_storage/include"
    "${FW}/software_candidate/components/thm_update/include"
    "${FW}/software_candidate/components/thm_platform/include"
    "${FW}/software_candidate/components/thm_config/include"
    "${FW}/software_candidate/components/thm_modes/include"
    "${FW}/software_candidate/components/thm_safety/include"
    "${FW}/software_candidate/components/thm_diagnostics/include"
    "${FW}/host/components/thm_contracts/include"
    "${FW}/host/components/thm_modes/include"
    "${FW}/host/components/thm_sensor/include"
    "${FW}/host/components/thm_safety/include"
    "${FW}/host/components/thm_fan/include"
    "${FW}/host/components/thm_heater/include"
    "${FW}/host/components/thm_regulation/include"
    "${FW}/host/components/thm_output_gate/include"
    "${FW}/host/components/thm_diagnostics/include"
    "${FW}/host/components/thm_local_ui/include"
    "${FW}/host/components/thm_config/include"
    "${FW}/candidate_sodium/main"
    PRIV_REQUIRES esp-tls lwip freertos heap esp_hw_support esp_timer esp_event esp_netif esp_wifi nvs_flash app_update esp_partition spi_flash efuse mbedtls espressif__libsodium)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fstack-usage)
if(THERMION_SELECTED_RUNTIME)
    if(THERMION_SELECTED_BOOT_METRICS)
        set_property(SOURCE selected_runtime.cpp APPEND PROPERTY COMPILE_DEFINITIONS THERMION_SELECTED_BOOT_METRICS=1)
    else()
        set_property(SOURCE selected_runtime.cpp APPEND PROPERTY COMPILE_DEFINITIONS THERMION_SELECTED_BOOT_METRICS=0)
    endif()
    include("${CMAKE_CURRENT_LIST_DIR}/asset_build.cmake")
    thm_attach_web_asset(${COMPONENT_LIB} "${FW}/web_ui")
endif()

# Only the separately named ELF retains these explicit qualification
# entry points. Ordinary selected/fixture builds still garbage collect
# all worker and probe code. No application entry calls either function.
if(THERMION_RETAINED_PREVIEW_BRIDGE)
    target_link_libraries(${COMPONENT_LIB} INTERFACE
        "-Wl,--undefined=thm_async_target_domain_arm"
        "-Wl,--undefined=thm_async_target_domain_turn"
        "-Wl,--undefined=thm_async_target_domain_diagnostic"
        "-Wl,--undefined=thm_async_target_domain_present"
        "-Wl,--undefined=thm_selected_status_request_probe")
endif()
