set(COMPONENT_SRCDIRS "src port")
set(COMPONENT_ADD_INCLUDEDIRS "port")
set(COMPONENT_PRIV_INCLUDEDIRS "src")
set(COMPONENT_REQUIRES "retro-go prboom")
set(COMPONENT_ADD_LDFRAGMENTS "linker.lf")
register_component()

rg_setup_compile_options(
    -O2
    -DNDEBUG
    -Wno-error
    -Wno-format # JE_longint is long on this compiler
    -Wno-format-truncation
    -Wno-missing-field-initializers
    -include ${CMAKE_CURRENT_LIST_DIR}/port/tyr_prefix.h
)

# TYRTEST=1: the game plays itself and reports over the serial port (port/tyr_selftest.c)
if("$ENV{TYRTEST}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TYR_SELFTEST=1)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=rg_input_read_gamepad")
endif()
