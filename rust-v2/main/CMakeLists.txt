idf_component_register(SRCS "bridge.c" INCLUDE_DIRS "." PRIV_REQUIRES nvs_flash esp_adc esp_driver_gpio esp_timer esp_pm esp_hw_support)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    find_program(CARGO cargo REQUIRED)
    set(RUST_TARGET riscv32imac-unknown-none-elf)
    set(RUST_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
    set(ARCHIVE "${CMAKE_BINARY_DIR}/cargo/${RUST_TARGET}/release/libhue_pad.a")
    add_custom_target(pad_rust
        COMMAND "${CARGO}" build --locked --target ${RUST_TARGET} --release --target-dir "${CMAKE_BINARY_DIR}/cargo"
        WORKING_DIRECTORY "${RUST_DIR}"
        BYPRODUCTS "${ARCHIVE}"
        VERBATIM)
    add_dependencies(${COMPONENT_LIB} pad_rust)
    target_link_libraries(${COMPONENT_LIB} PRIVATE "${ARCHIVE}")
endif()
