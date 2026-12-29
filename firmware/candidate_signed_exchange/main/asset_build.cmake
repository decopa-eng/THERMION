# Shared selected-runtime asset build rule. Call after idf_component_register.
# Keep generated output in the individual build tree: no source-tree write,
# no manual pack step, no shared output between target and SDK Linux builds.
function(thm_attach_web_asset component web_root)
    idf_build_get_property(web_python PYTHON)
    if(NOT web_python)
        message(FATAL_ERROR "Missing ESP-IDF Python interpreter")
    endif()
    set(output_dir "${CMAKE_BINARY_DIR}/generated/thermion_web")
    set(output "${output_dir}/web_asset_data.hpp")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${web_python}" "${web_root}/pack_asset.py"
                --source "${web_root}/assets/index.html" --output "${output}"
        DEPENDS "${web_root}/pack_asset.py" "${web_root}/assets/index.html"
                "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
        COMMENT "Generating original THERMION compressed preview"
        VERBATIM)
    add_custom_target(thm_selected_web_asset DEPENDS "${output}")
    add_dependencies("${component}" thm_selected_web_asset)
    target_include_directories("${component}" PRIVATE "${output_dir}")
endfunction()
