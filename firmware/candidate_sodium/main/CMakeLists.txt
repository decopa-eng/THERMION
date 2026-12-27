idf_component_register(SRCS "entry.cpp" "sodium_verifier.cpp" "vectors.cpp"
    PRIV_INCLUDE_DIRS "." "../../software_candidate/components/thm_contracts/include" "../../host/components/thm_contracts/include"
    PRIV_REQUIRES espressif__libsodium)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)
