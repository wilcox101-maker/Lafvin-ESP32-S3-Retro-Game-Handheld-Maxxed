set(COMPONENT_SRCDIRS "src src/lua src/lexaloffle port")
set(COMPONENT_ADD_INCLUDEDIRS "port")
set(COMPONENT_PRIV_INCLUDEDIRS "src src/lua src/lexaloffle src/data ../../../components/retro-go/libs/lodepng")
set(COMPONENT_REQUIRES "retro-go")
set(COMPONENT_ADD_LDFRAGMENTS "linker.lf")
register_component()

rg_setup_compile_options(
    -O2
    -DNDEBUG
    -DP8_STACK=24576
    -Wno-error
    -Wno-format
    -Wno-unused-function -Wno-char-subscripts -Wno-type-limits -Wno-missing-field-initializers
    -include ${CMAKE_CURRENT_LIST_DIR}/port/p8_prefix.h
)

# P8TEST=1: buttons press themselves and the state is reported over the serial port (port/p8_selftest.c)
if("$ENV{P8TEST}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE P8_SELFTEST=1)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=rg_input_read_gamepad")
endif()
