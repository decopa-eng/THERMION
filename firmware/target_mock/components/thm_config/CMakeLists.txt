idf_component_register(SRCS "../../../host/components/thm_config/mock_config.cpp" "../../../host/components/thm_config/mock_fault_journal.cpp" INCLUDE_DIRS "../../../host/components/thm_config/include" REQUIRES thm_contracts)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
