idf_component_register(SRCS "sdk_contract.cpp" PRIV_REQUIRES esp_http_server PRIV_INCLUDE_DIRS "../../include")
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
