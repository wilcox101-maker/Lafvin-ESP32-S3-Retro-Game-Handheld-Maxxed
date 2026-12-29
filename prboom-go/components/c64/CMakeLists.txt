idf_component_register(
    SRCS c64_main.cpp c64_media.cpp c64_keyboard.cpp
    INCLUDE_DIRS "."
    REQUIRES retro-go frodo-lite)
rg_setup_compile_options(-O2 -DFRODO_ESP32 -DPRECISE_CPU_CYCLES=1 -DPRECISE_CIA_CYCLES=1 -Wno-missing-field-initializers)

# C64TEST=<frames>: the app presses fire now and then, saves, loads and resets, and reports over the
# serial port. For runs in QEMU, see tools/lafvin/c64_qemu.sh
if(DEFINED ENV{C64TEST} AND NOT "$ENV{C64TEST}" STREQUAL "0" AND NOT "$ENV{C64TEST}" STREQUAL "")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE C64_SELFTEST=$ENV{C64TEST})
endif()
