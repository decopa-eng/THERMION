idf_component_register(SRCS "../../../host/components/thm_runtime/runtime.cpp" INCLUDE_DIRS "../../../host/components/thm_runtime/include" REQUIRES thm_contracts PRIV_REQUIRES thm_platform)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
