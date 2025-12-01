# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(RFID_Leitor C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Diretórios de include
include_directories(
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/lib
    ${CMAKE_CURRENT_LIST_DIR}/lib/FatFs_SPI/include
    ${CMAKE_CURRENT_LIST_DIR}/lib/pn532 
    ${CMAKE_CURRENT_LIST_DIR}/lib/display 
    ${CMAKE_CURRENT_LIST_DIR}/src/config 
    ${CMAKE_CURRENT_LIST_DIR}/src/hal 
    ${CMAKE_CURRENT_LIST_DIR}/src/services
    ${CMAKE_CURRENT_LIST_DIR}/src/services/network
    ${CMAKE_CURRENT_LIST_DIR}/src/services/storage
    ${CMAKE_CURRENT_LIST_DIR}/src/services/ui 
    ${CMAKE_CURRENT_LIST_DIR}/src/services/access
)

# Subdiretório da lib FatFS
add_subdirectory(lib/FatFs_SPI)

# Add executable. Default name is the project name, version 0.1
add_executable(${PROJECT_NAME} 
            src/main.c

            lib/pn532/pn532_rpi.c
            lib/pn532/pn532.c
            lib/display/st7735.c
            lib/display/fonts.c

            src/hal/relay_hal.c 
            src/hal/buzzer_hal.c
            src/hal/rfid_hal.c
            src/hal/serial_hal.c
            src/hal/spi_dma.c
            src/services/network/network_manager.c
            src/services/network/api_client.c
            src/services/access/access_controller.c 
            src/services/storage/offline_cache.c 
            src/services/storage/sd_manager.c 
            src/services/ui/ui_controller.c
            )

pico_set_program_name(${PROJECT_NAME} "RFID_Leitor")
pico_set_program_version(${PROJECT_NAME} "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(${PROJECT_NAME} 1)
pico_enable_stdio_usb(${PROJECT_NAME} 1)

# Add the standard library to the build
target_link_libraries(${PROJECT_NAME}
        pico_stdlib
        )

# Add the standard include files to the build
target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(${PROJECT_NAME} 
        pico_stdlib
        hardware_spi
        hardware_pwm
        fatfs_spi
        pico_cyw43_arch_lwip_threadsafe_background
        hardware_i2c
        )

pico_add_extra_outputs(${PROJECT_NAME})

