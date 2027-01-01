# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      CMakeLists.txt
#       Purpose :   The library, as an ESP-IDF component. Its parts are in parts.cmake.
#       Date :      11th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
set(LIBDIR ${CMAKE_CURRENT_LIST_DIR})
if (NOT EXISTS ${LIBDIR}/../shared/environment/library.cmake)
    execute_process(COMMAND git submodule update --init source/shared WORKING_DIRECTORY ${LIBDIR}/../..)
endif()
#
#       What it needs of ESP-IDF : it has no sound, so not the codec.
#
set(LIBRARY_REQUIRES pthread lwip esp_eth esp_netif esp_event esp_http_client mbedtls esp_timer esp_driver_usb_serial_jtag
    esp_driver_i2c esp_driver_gpio esp_lcd esp_hw_support esp_mm heap usb esp_driver_gptimer fatfs sdmmc
    esp_driver_sdmmc esp_driver_ppa)
include(${LIBDIR}/../shared/environment/library.cmake)
if (CMAKE_BUILD_EARLY_EXPANSION)
    return()                                                                        # (ESP-IDF was only asking what it needs.)
endif()
#
#       Display lines in each waiting row : fewer than the usual 8 take less internal RAM.
#
target_compile_definitions(${COMPONENT_LIB} PRIVATE ROW_LINES=3)
