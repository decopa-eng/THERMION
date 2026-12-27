set(CAND "${CMAKE_CURRENT_LIST_DIR}/../../software_candidate/components")
idf_component_register(SRCS "entry.cpp" "api_fixture.cpp"
    "${CAND}/thm_wifi/network_status_owner.cpp"
    "${CAND}/thm_mqtt/mqtt_message_reader.cpp"
    "${CAND}/thm_http/http_api_wire.cpp"
    "${CAND}/thm_mqtt/mqtt_api_wire.cpp"
    "${CAND}/thm_websocket/websocket_api_wire.cpp"
    "${CAND}/thm_api/api_wire_input.cpp"
    "${CAND}/thm_web_ui/web_ui_proof.cpp"
    "${CAND}/thm_http/api_eof_socket_ingress.cpp"
    "${CAND}/thm_printer_snapmaker/snapmaker_status_request.cpp"
    PRIV_INCLUDE_DIRS
    "${CAND}/thm_contracts/include"
    "${CAND}/thm_wifi/include"
    "${CAND}/thm_http/include"
    "${CAND}/thm_printer_snapmaker/include"
    "${CMAKE_CURRENT_LIST_DIR}/../../host/components/thm_contracts/include"
    "${CMAKE_CURRENT_LIST_DIR}/../../../tools/offline"
    PRIV_REQUIRES lwip)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
