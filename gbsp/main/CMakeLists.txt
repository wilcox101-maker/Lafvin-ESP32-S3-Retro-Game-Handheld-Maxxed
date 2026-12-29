include("${CMAKE_CURRENT_LIST_DIR}/../components/gbsp-libretro/core_selection.cmake")
set(COMPONENT_SRCS "main.c")
set(COMPONENT_ADD_INCLUDEDIRS ".")
set(COMPONENT_REQUIRES "retro-go gbsp-libretro")
register_component()
rg_setup_compile_options(-O3)
message(STATUS "gpSP CPU: ${GBSP_CORE}")
target_compile_definitions(${COMPONENT_LIB} PRIVATE RG_BUILD_RELEASE=$<BOOL:${RG_BUILD_RELEASE}>)

# GBATEST=1: the game plays itself and reports over the serial port (gbsp_selftest.h)
set(GBATEST_PIC 600)     # GBATEST_PIC: frames between pictures
set(GBATEST_START 0)   # GBATEST_START=1: only START, six frames in every ninety (skips opening scenes); 2: A through the menus, then A held and steering (a race)
set(GBATEST_MENU 1)    # GBATEST_MENU=0: leave out the save, load and reset pass after frame 1000
set(GBATEST_NOHLE 0)  # GBATEST_NOHLE=1: no native m4a sound mixer shortcut
set(GBATEST_SKIP -1)   # GBATEST_SKIP=n: always leave out n frames after a drawn one (-1: automatic)
foreach(v PIC START MENU NOHLE SKIP)
    if(NOT "$ENV{GBATEST_${v}}" STREQUAL "")
        set(GBATEST_${v} "$ENV{GBATEST_${v}}")
    endif()
endforeach()
if(NOT "$ENV{GBATEST_ROMSUM}" STREQUAL "")   # GBATEST_ROMSUM=1: every 15 frames, check the game data held in memory against the file
    add_compile_definitions(GBSP_SELFTEST_ROMSUM=1)
endif()
if(DEFINED ENV{GBATEST} AND NOT "$ENV{GBATEST}" STREQUAL "0")
    set(GBATEST_FRAMES 1800)
    if(DEFINED ENV{GBATEST_FRAMES})
        set(GBATEST_FRAMES $ENV{GBATEST_FRAMES})
    endif()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE GBSP_SELFTEST=1 GBSP_SELFTEST_FRAMES=${GBATEST_FRAMES}
        GBSP_SELFTEST_MENU_FRAMES=900 GBSP_SELFTEST_PIC_EVERY=${GBATEST_PIC}
        GBSP_SELFTEST_START_ONLY=${GBATEST_START} GBSP_SELFTEST_MENU=${GBATEST_MENU} GBSP_SELFTEST_NOHLE=${GBATEST_NOHLE}
        GBSP_SELFTEST_SKIP=${GBATEST_SKIP})
endif()
