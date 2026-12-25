idf_component_register(SRCS "entry.cpp" "../../host/components/thm_app/foundation.cpp" PRIV_INCLUDE_DIRS "../../host/components/thm_app/include" PRIV_REQUIRES thm_contracts thm_platform thm_runtime)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
