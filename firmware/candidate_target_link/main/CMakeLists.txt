set(CAND "${CMAKE_CURRENT_LIST_DIR}/../../software_candidate/components")
idf_component_register(SRCS "entry.cpp" "advisory_fixture.cpp"
    "${CAND}/thm_wifi/network_status_owner.cpp"
    "${CAND}/thm_http/http_response_reader.cpp"
    "${CAND}/thm_mqtt/mqtt_message_reader.cpp"
    "${CAND}/thm_websocket/websocket_message_reader.cpp"
    "${CAND}/thm_printer_bambu/bambu_report_observation.cpp"
    "${CAND}/thm_printer_klipper/moonraker_observation.cpp"
    "${CAND}/thm_printer_prusa/prusalink_observation.cpp"
    "${CAND}/thm_printer_snapmaker/snapmaker_status_observation.cpp"
    "${CAND}/thm_modes/modes_advisory_reader.cpp"
    PRIV_INCLUDE_DIRS
    "${CAND}/thm_contracts/include"
    "${CAND}/thm_wifi/include"
    "${CAND}/thm_http/include"
    "${CAND}/thm_printer_bambu/include"
    "${CAND}/thm_printer_klipper/include"
    "${CAND}/thm_printer_prusa/include"
    "${CAND}/thm_printer_snapmaker/include"
    "${CMAKE_CURRENT_LIST_DIR}/../../../tools/offline")
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
