cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# C++ Support
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME kitchen-alarm-system)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})

# Enable interprocedural optimization (LTO)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)

# Compiler guard
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  message(
    FATAL_ERROR
    "Unsupported compiler ${CMAKE_CXX_COMPILER_ID}."
    "Only GCC and Clang are allowed."
  )
endif()

# Report build type
message(STATUS "Build type: " ${CMAKE_BUILD_TYPE})

# Report the active compiler
message(
  STATUS
  "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
)

# Enable CMake support for ASM, C and C++ languages
enable_language(C ASM CXX)

# Global compile options
add_compile_options(-Os)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Compile options
target_compile_options(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    # Fail on warnings in project sources.
    "-Wall;-Wextra;-pedantic-errors;-Werror"
    # Debug only: more debug info.
    "$<$<CONFIG:Debug>:-g3>"
)

# Compile definitions
target_compile_definitions(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    # ETL runtime checks + verbose diagnostics.
    "$<$<CONFIG:Debug>:ETL_LOG_ERRORS;ETL_CHECK_PUSH_POP;ETL_CHECK_INDEX_OPERATOR;ETL_CHECK_EXTRA;ETL_DEBUG>"
)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Build a patched HAL I2C driver (master-DMA-only) from the build tree.
set(
  HAL_I2C_SOURCE
  ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F0xx_HAL_Driver/Src/stm32f0xx_hal_i2c.c
)
set(
  HAL_I2C_PATCH
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patches/stm32f0xx_hal_i2c.patch
)
set(HAL_I2C_PATCHED_SOURCE ${CMAKE_CURRENT_BINARY_DIR}/stm32f0xx_hal_i2c.c)
find_program(PATCH_EXECUTABLE patch REQUIRED)
# Apply the patch to the source file.
execute_process(
  COMMAND
    ${PATCH_EXECUTABLE} --batch --forward --silent -p1 -o
    ${HAL_I2C_PATCHED_SOURCE} -i ${HAL_I2C_PATCH} ${HAL_I2C_SOURCE}
  RESULT_VARIABLE HAL_I2C_PATCH_RESULT
)
if(NOT HAL_I2C_PATCH_RESULT EQUAL 0)
  message(FATAL_ERROR "Failed to patch HAL I2C driver")
endif()
# Exclude the source file from compilation.
set_source_files_properties(
  ${HAL_I2C_SOURCE}
  TARGET_DIRECTORY STM32_Drivers
  PROPERTIES HEADER_FILE_ONLY TRUE
)
# Add the patched file to the target.
target_sources(STM32_Drivers PRIVATE ${HAL_I2C_PATCHED_SOURCE})
# Add the source file and the patch to configure dependencies.
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS ${HAL_I2C_SOURCE} ${HAL_I2C_PATCH}
)

include(FetchContent)

# etl
FetchContent_Declare(
  etl
  GIT_REPOSITORY https://github.com/ETLCPP/etl.git
  GIT_TAG 20.49.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(etl)

# u8g2
FetchContent_Declare(
  u8g2
  GIT_REPOSITORY https://github.com/olikraus/u8g2.git
  GIT_TAG 2.37.1
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(u8g2)

# Trim unused features from u8g2.
target_compile_definitions(
  u8g2
  PUBLIC
    U8G2_WITHOUT_CLIP_WINDOW_SUPPORT
    U8G2_WITHOUT_FONT_ROTATION
    U8G2_WITHOUT_UNICODE
)

# Link directories setup
target_link_directories(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
  # Add user defined library search paths
)

# Add sources to executable
target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE Core/Src/main.cpp Core/Src/i2c1.cpp
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE Core/Music)

# Add project symbols (macros)
target_compile_definitions(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
  # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries. Plain signature on purpose.
target_link_libraries(${CMAKE_PROJECT_NAME} stm32cubemx etl::etl u8g2)
