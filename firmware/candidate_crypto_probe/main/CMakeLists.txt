idf_component_register(SRCS "entry.cpp" PRIV_REQUIRES mbedtls)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
