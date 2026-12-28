set(CAND "${CMAKE_CURRENT_LIST_DIR}/../../main")
set(COMP "${CAND}/../../software_candidate/components")
set(HTTP "${COMP}/thm_http")
set(PRUSA "${COMP}/thm_printer_prusa")
set(MOON "${COMP}/thm_printer_klipper")
set(BAMBU "${COMP}/thm_printer_bambu")
set(SNAP "${COMP}/thm_printer_snapmaker")
set(SODIUM "${CAND}/../../../sodium-install")
idf_component_register(SRCS "runtime.cpp" "${CAND}/candidate_printer.cpp" "${CAND}/printer_http_exchange.cpp" "${CAND}/local_stream.cpp" "${BAMBU}/bambu_report_observation.cpp" "${SNAP}/snapmaker_status_observation.cpp" "${SNAP}/snapmaker_status_request.cpp" "${COMP}/thm_mqtt/mqtt_message_reader.cpp" "${CAND}/sdk_local_tls.cpp" "${CAND}/platform_clock.cpp" "${HTTP}/http_response_reader.cpp" "${PRUSA}/prusalink_observation.cpp" "${MOON}/moonraker_observation.cpp"
    PRIV_INCLUDE_DIRS "${CAND}" "${BAMBU}/include" "${SNAP}/include" "${SODIUM}/include" "${HTTP}/include" "${PRUSA}/include" "${MOON}/include" "${CAND}/../../../tools/offline" "${CAND}/../../software_candidate/components/thm_contracts/include"
    PRIV_REQUIRES esp-tls mbedtls)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
target_link_libraries(${COMPONENT_LIB} PRIVATE "${SODIUM}/lib/libsodium.a")
