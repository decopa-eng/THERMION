idf_component_register(SRCS "probe.cpp" INCLUDE_DIRS ".")
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -fno-builtin -Wall -Wextra -Werror)
