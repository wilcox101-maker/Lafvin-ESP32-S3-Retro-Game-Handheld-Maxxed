cmake_minimum_required(VERSION 3.5)
set(COMPONENTS "main retro-go prboom")
# The C64 lives in this app too: Doom leaves room in the kit's 2 MB partition, and the system code
# is there already. The other boards' partitions are smaller.
if(RG_BUILD_TARGET MATCHES "LAFVIN")
    set(COMPONENTS "${COMPONENTS} frodo-lite c64")
endif()
set(RG_ENABLE_NETWORKING 0)
include(../base.cmake)
project(prboom-go)
