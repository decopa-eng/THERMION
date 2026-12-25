idf_component_register(SRCS "mock_unavailable_storage.cpp" INCLUDE_DIRS "include" REQUIRES thm_contracts PRIV_REQUIRES thm_platform)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
