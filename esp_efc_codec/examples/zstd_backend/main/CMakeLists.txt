set(TEST_APP_GIPHY_Z "${CMAKE_CURRENT_LIST_DIR}/../../../test_app/main/assets/giphy_z.efc")
set(GEN_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/../scripts/gen_zstd_efc.py")
set(GEN_GIPHY_Z "${CMAKE_CURRENT_BINARY_DIR}/giphy_z.efc")
set(GEN_GIPHY_ZSTD "${CMAKE_CURRENT_BINARY_DIR}/giphy_zstd.efc")

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" "${GEN_SCRIPT}"
                --src-z "${TEST_APP_GIPHY_Z}"
                --out-z "${GEN_GIPHY_Z}"
                --out-zstd "${GEN_GIPHY_ZSTD}"
        RESULT_VARIABLE gen_res
    )
    if(NOT gen_res EQUAL 0)
        message(FATAL_ERROR "Failed to pre-generate giphy_z.efc and giphy_zstd.efc")
    endif()
endif()

idf_component_register(
    SRCS "zstd_backend_main.c" "zstd_dec.c"
    INCLUDE_DIRS "."
    EMBED_FILES "${GEN_GIPHY_Z}" "${GEN_GIPHY_ZSTD}"
    REQUIRES esp_timer esp_efc_codec
)
