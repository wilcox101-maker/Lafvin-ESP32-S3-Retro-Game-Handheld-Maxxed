include("${CMAKE_CURRENT_LIST_DIR}/core_selection.cmake")

set(GPSP_SRCS cheats.c cpu.cpp gba_cc_lut.c gpsp_persistence.c gba_memory.c gbp.c input.c main.c
    memmap.c rfu.c savestate.c serial.c sound.c video.cpp)
set(GPSP_REQUIRES retro-go)
if(GBSP_CORE STREQUAL "s3")
    list(APPEND GPSP_SRCS cpu_threaded.c xtensa/xtensa_stub.c xtensa/xt_fastmem.S)
    list(APPEND GPSP_REQUIRES xjit esp_mm)
endif()

idf_component_register(SRCS ${GPSP_SRCS}
    INCLUDE_DIRS "." "libretro/libretro-common/include"
    REQUIRES ${GPSP_REQUIRES})

rg_setup_compile_options(
    -O3 -fomit-frame-pointer -ffast-math
    -DOVERCLOCK_60FPS -DROM_BUFFER_SIZE=8
    -Wno-unused-variable -Wno-implicit-fallthrough
    -Wno-missing-field-initializers -Wno-error=unused-label -Wno-unused-label
)
if(GBSP_CORE STREQUAL "s3")
    # PUBLIC: these also change the layout of structures the app shares with the core
    target_compile_definitions(${COMPONENT_LIB} PUBLIC HAVE_DYNAREC XTENSA_ARCH SMALL_TRANSLATION_CACHE)
    # The translator expands its emitter in thousands of places, so build it for size, with its
    # literals next to the code (Xtensa l32r only reaches 256 KB back)
    set_source_files_properties(cpu_threaded.c PROPERTIES COMPILE_OPTIONS "-Os;-mtext-section-literals")
endif()
target_compile_definitions(${COMPONENT_LIB} PRIVATE RG_BUILD_RELEASE=$<BOOL:${RG_BUILD_RELEASE}>)
if(NOT "$ENV{GBATEST_ROMSUM}" STREQUAL "")   # test aid, see tools/lafvin/gba_qemu.sh
    target_compile_definitions(${COMPONENT_LIB} PRIVATE GBSP_SELFTEST_ROMSUM=1)
endif()
