idf_component_register(SRCS "mock_hal.cpp" INCLUDE_DIRS "include" REQUIRES thm_contracts PRIV_REQUIRES thm_platform thm_board)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
