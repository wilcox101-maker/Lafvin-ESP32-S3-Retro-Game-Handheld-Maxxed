cmake_minimum_required(VERSION 3.5)
set(COMPONENTS "main retro-go wifi esp_http_server")
if("$ENV{STORETEST}" STREQUAL "1") # a network cable for launcher/main/store_selftest.c
    list(APPEND COMPONENTS esp_eth)
endif()
include(../base.cmake)
project(launcher)
