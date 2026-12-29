idf_component_register(
    SRCS 1541d64.cpp 1541fs.cpp 1541gcr.cpp 1541t64.cpp C64.cpp CIA.cpp CPU1541.cpp CPUC64.cpp CPU_common.cpp
         Cartridge.cpp Display_rg.cpp IEC.cpp Prefs.cpp REU.cpp SID.cpp Tape.cpp VIA.cpp VIC.cpp
    INCLUDE_DIRS ".")
rg_setup_compile_options(-O2 -DFRODO_ESP32 -DPRECISE_CPU_CYCLES=1 -DPRECISE_CIA_CYCLES=1
    -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function -Wno-sign-compare)
