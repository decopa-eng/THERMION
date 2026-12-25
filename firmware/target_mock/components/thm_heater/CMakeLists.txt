idf_component_register(SRCS "../../../host/components/thm_heater/mock_heater.cpp" INCLUDE_DIRS "../../../host/components/thm_heater/include" REQUIRES thm_contracts)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
