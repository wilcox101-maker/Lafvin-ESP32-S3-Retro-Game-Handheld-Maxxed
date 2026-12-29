file(GLOB ENGINE_SRCS ${CMAKE_CURRENT_LIST_DIR}/engine/*.c)
idf_component_register(
    SRCS ${ENGINE_SRCS} port/esp_printf.c port/esp_parallel.c port/esp_extmem.c
         port/qk_video.c port/qk_audio.c port/qk_input.c port/qk_system.c port/qk_selftest.c
    INCLUDE_DIRS port engine
    REQUIRES retro-go esp_timer esp_app_format)
rg_setup_compile_options()
target_compile_definitions(${COMPONENT_LIB} PRIVATE RG_BUILD_RELEASE=$<BOOL:${RG_BUILD_RELEASE}>)
# As the author builds it: the engine relies on old C rules and pointer/integer mixes, and the
# per-pixel loops gain from -O3
set_source_files_properties(${ENGINE_SRCS} PROPERTIES COMPILE_OPTIONS
    "-O2;-fpermissive;-w;-fno-strict-aliasing")
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/engine/d_scan.c ${CMAKE_CURRENT_LIST_DIR}/engine/d_polyse.c
    PROPERTIES COMPILE_OPTIONS "-O3;-fpermissive;-w;-fno-strict-aliasing")
if(DEFINED ENV{QKTEST} AND NOT "$ENV{QKTEST}" STREQUAL "0")
    target_compile_definitions(${COMPONENT_LIB} PUBLIC QK_SELFTEST=1)
endif()
if(NOT "$ENV{QKBENCH}" STREQUAL "")   # QKBENCH=2: the title demos run as timedemos and print their frame rates
    target_compile_definitions(${COMPONENT_LIB} PRIVATE FORCE_TIME_DEMO=$ENV{QKBENCH})
endif()
