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

# Build patched HAL drivers from the build tree.
set(HAL_DRIVER_REL_DIR Drivers/STM32F0xx_HAL_Driver)
set(HAL_DRIVER_SOURCE_DIR ${CMAKE_SOURCE_DIR}/${HAL_DRIVER_REL_DIR})
set(HAL_DRIVER_BUILD_DIR ${CMAKE_BINARY_DIR}/${HAL_DRIVER_REL_DIR})
set(
  HAL_PATCH_FILES
  ${CMAKE_SOURCE_DIR}/cmake/patches/stm32f0xx_hal_i2c.patch
  ${CMAKE_SOURCE_DIR}/cmake/patches/stm32f0xx_hal_tim.patch
)
# Copy the pristine HAL tree into the build tree, then patch it in place.
file(COPY ${HAL_DRIVER_SOURCE_DIR}/ DESTINATION ${HAL_DRIVER_BUILD_DIR})
find_program(PATCH_TOOL patch REQUIRED)
foreach(patch_file IN LISTS HAL_PATCH_FILES)
  execute_process(
    COMMAND
      ${PATCH_TOOL} -d ${CMAKE_BINARY_DIR} -p1 --batch --forward --silent -i
      ${patch_file}
    COMMAND_ERROR_IS_FATAL ANY
  )
endforeach()
# Redirect STM32_Drivers from the source-tree HAL files to the patched copies.
get_target_property(hal_driver_sources STM32_Drivers SOURCES)
list(FILTER hal_driver_sources INCLUDE REGEX "^.*${HAL_DRIVER_REL_DIR}/")
set_source_files_properties(
  ${hal_driver_sources}
  TARGET_DIRECTORY STM32_Drivers
  PROPERTIES HEADER_FILE_ONLY TRUE
)
list(
  TRANSFORM hal_driver_sources
  REPLACE "^.*${HAL_DRIVER_REL_DIR}/" "${HAL_DRIVER_BUILD_DIR}/"
  OUTPUT_VARIABLE hal_driver_build_sources
)
target_sources(STM32_Drivers PRIVATE ${hal_driver_build_sources})
# Re-run CMake when a patch or a pristine HAL source file changes.
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS ${HAL_PATCH_FILES} ${hal_driver_sources}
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

# # Collect .xbm files.
# file(GLOB_RECURSE BITMAPS CONFIGURE_DEPENDS Core/Bitmap/*.xbm)

# # Add sources to executable
# target_sources(
#   ${CMAKE_PROJECT_NAME}
#   PRIVATE Core/Src/main.cpp Core/Src/i2c1.cpp ${BITMAPS}
# )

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
