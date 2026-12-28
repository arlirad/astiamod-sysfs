cmake_minimum_required(VERSION 3.20)
project(astiamod_sysfs LANGUAGES CXX)
include(CTest)

if(NOT DEFINED ASTIA_KERNEL_SOURCE_DIR)
    get_filename_component(ASTIA_KERNEL_SOURCE_DIR
                           "${CMAKE_CURRENT_SOURCE_DIR}/../astiakrn" ABSOLUTE)
endif()

if(NOT DEFINED ARCH)
    set(ARCH x86_64)
endif()
if(NOT DEFINED ASTIA_ARCH_INCLUDE_DIR)
    set(ASTIA_ARCH_INCLUDE_DIR "${ASTIA_KERNEL_SOURCE_DIR}/include/arch/${ARCH}")
endif()
if(NOT DEFINED ASTIA_COMPILER_HAS_GENERAL_REGS_ONLY)
    set(ASTIA_COMPILER_HAS_GENERAL_REGS_ONLY FALSE)
endif()

add_subdirectory(sysfs)
