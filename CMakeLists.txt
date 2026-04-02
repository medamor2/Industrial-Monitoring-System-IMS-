cmake_minimum_required(VERSION 3.5)

# Industrial Monitoring System - CMake Build Configuration
# Author: Mohamed Moncef Amor

# Project Definition
project(IndustrialMonitoringSystem
    VERSION 1.0.0
    LANGUAGES C CXX
)

# ==============================================================================
# CONFIGURATION OPTIONS
# ==============================================================================

set(PLATFORM "ESP32" CACHE STRING "Target platform: ESP32 or STM32")
set(ENABLE_TESTS ON CACHE BOOL "Enable unit tests")
set(ENABLE_DOCS ON CACHE BOOL "Enable documentation generation")

# ==============================================================================
# COMPILER SETTINGS
# ==============================================================================

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Optimization and debugging flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic")

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Platform: ${PLATFORM}")

# ==============================================================================
# PLATFORM-SPECIFIC SETTINGS
# ==============================================================================

if(PLATFORM STREQUAL "ESP32")
    # ESP-IDF integration would go here
    add_definitions(-DACTIVE_PLATFORM=PLATFORM_ESP32)
elseif(PLATFORM STREQUAL "STM32")
    add_definitions(-DACTIVE_PLATFORM=PLATFORM_STM32)
else()
    message(WARNING "Unknown platform: ${PLATFORM}")
endif()

# ==============================================================================
# INCLUDE DIRECTORIES
# ==============================================================================

include_directories(
    ${PROJECT_SOURCE_DIR}/firmware/include
)

# ==============================================================================
# FIRMWARE SOURCES
# ==============================================================================

set(FIRMWARE_SOURCES
    firmware/src/main.cpp
    firmware/src/sensor_manager.cpp
    firmware/src/anomaly_detection.cpp
    firmware/src/communication.cpp
)

set(FIRMWARE_HEADERS
    firmware/include/config.h
    firmware/include/sensor_manager.h
    firmware/include/anomaly_detection.h
    firmware/include/communication.h
)

# ==============================================================================
# FIRMWARE LIBRARY
# ==============================================================================

add_library(imslib STATIC
    ${FIRMWARE_SOURCES}
)

target_include_directories(imslib PUBLIC
    ${PROJECT_SOURCE_DIR}/firmware/include
)

# Platform-specific linking
if(PLATFORM STREQUAL "ESP32")
    # Would link against ESP-IDF libraries
    # target_link_libraries(imslib PUBLIC esp_idf_libs)
elseif(PLATFORM STREQUAL "STM32")
    # Would link against STM32 HAL libraries
    # target_link_libraries(imslib PUBLIC stm32_hal)
endif()

# ==============================================================================
# MAIN APPLICATION
# ==============================================================================

# For simulation/testing on host, create an executable
if(NOT PLATFORM STREQUAL "ESP32")
    add_executable(ims_sim firmware/src/main.cpp)
    target_link_libraries(ims_sim PRIVATE imslib m)
endif()

# ==============================================================================
# DOCUMENTATION
# ==============================================================================

if(ENABLE_DOCS)
    # Doxygen documentation
    find_package(Doxygen OPTIONAL_COMPONENTS dot)
    if(DOXYGEN_FOUND)
        set(DOXYGEN_IN "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in")
        set(DOXYGEN_OUT "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile")

        configure_file(${DOXYGEN_IN} ${DOXYGEN_OUT} @ONLY)

        add_custom_target(docs
            COMMAND ${DOXYGEN_EXECUTABLE} ${DOXYGEN_OUT}
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Generating API documentation with Doxygen"
            VERBATIM
        )
    endif()
endif()

# ==============================================================================
# UNIT TESTS
# ==============================================================================

if(ENABLE_TESTS)
    enable_testing()

    # Test executable (if using a test framework)
    # add_executable(test_ims tests/test_main.cpp)
    # target_link_libraries(test_ims PRIVATE imslib gtest_main)
    # add_test(NAME IMS_Tests COMMAND test_ims)
endif()

# ==============================================================================
# BUILD SUMMARY
# ==============================================================================

message(STATUS "")
message(STATUS "========================================")
message(STATUS "  Industrial Monitoring System Build")
message(STATUS "========================================")
message(STATUS "Platform:        ${PLATFORM}")
message(STATUS "Build Type:      ${CMAKE_BUILD_TYPE}")
message(STATUS "Build Directory: ${CMAKE_BINARY_DIR}")
message(STATUS "Source Directory: ${CMAKE_SOURCE_DIR}")
message(STATUS "C++ Standard:    ${CMAKE_CXX_STANDARD}")
message(STATUS "========================================")
message(STATUS "")

# ==============================================================================
# INSTALLATION
# ==============================================================================

# Install headers
install(
    FILES ${FIRMWARE_HEADERS}
    DESTINATION include/ims
)

# Install library
install(
    TARGETS imslib
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Install documentation
if(ENABLE_DOCS)
    install(
        DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/
        DESTINATION share/doc/ims
    )
endif()
