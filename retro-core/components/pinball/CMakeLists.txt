# Space Cadet pinball needs the ESP32-S3's speed and 8 MB of PSRAM; on other chips the component is empty
if(IDF_TARGET STREQUAL "esp32s3")
    set(COMPONENT_SRCDIRS ".")
    set(COMPONENT_ADD_INCLUDEDIRS ".")
    register_component()
    # The engine tells its parts apart with dynamic_cast, so this component alone is built with type information
    rg_setup_compile_options(-O2 -frtti -Wno-error -Wno-unused -Wno-sign-compare)
else()
    idf_component_register(INCLUDE_DIRS ".")
endif()
