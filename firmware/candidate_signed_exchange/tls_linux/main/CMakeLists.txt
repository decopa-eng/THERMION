set(CAND "${CMAKE_CURRENT_LIST_DIR}/../../main")
set(COMP "${CAND}/../../software_candidate/components")
set(HTTP "${COMP}/thm_http")
set(PRUSA "${COMP}/thm_printer_prusa")
set(MOON "${COMP}/thm_printer_klipper")
idf_component_register(SRCS "runtime.cpp" "${CAND}/sdk_local_tls.cpp" "${CAND}/platform_clock.cpp" "${HTTP}/http_response_reader.cpp" "${PRUSA}/prusalink_observation.cpp" "${MOON}/moonraker_observation.cpp"
    PRIV_INCLUDE_DIRS "${CAND}" "${HTTP}/include" "${PRUSA}/include" "${MOON}/include" "${CAND}/../../../tools/offline" "${CAND}/../../software_candidate/components/thm_contracts/include"
    PRIV_REQUIRES esp-tls mbedtls)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
