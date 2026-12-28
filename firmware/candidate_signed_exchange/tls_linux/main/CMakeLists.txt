set(CAND "${CMAKE_CURRENT_LIST_DIR}/../../main")
idf_component_register(SRCS "runtime.cpp" "${CAND}/sdk_local_tls.cpp" "${CAND}/platform_clock.cpp"
    PRIV_INCLUDE_DIRS "${CAND}" "${CAND}/../../software_candidate/components/thm_contracts/include"
    PRIV_REQUIRES esp-tls mbedtls)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
