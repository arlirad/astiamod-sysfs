include("${ASTIA_KERNEL_SOURCE_DIR}/cmake/AstiaCompile.cmake")
include(CTest)

get_filename_component(ASTIA_SYSFS_SOURCE_DIR
                       "${CMAKE_CURRENT_SOURCE_DIR}/../src" ABSOLUTE)
set(ASTIA_SYSFS_SOURCES
    sysfs_model.cpp
    sysfs.cpp
    module_main.cpp)
set(ASTIA_SYSFS_HEADERS
    "${ASTIA_SYSFS_SOURCE_DIR}/sysfs_model.hpp"
    "${ASTIA_SYSFS_SOURCE_DIR}/sysfs.hpp"
    "${ASTIA_KERNEL_SOURCE_DIR}/include/astia/fs/filesystem.hpp"
    "${ASTIA_KERNEL_SOURCE_DIR}/include/astia/fs/mount.hpp"
    "${ASTIA_KERNEL_SOURCE_DIR}/include/astia/sysvars.hpp")

set(ASTIA_SYSFS_OBJECTS)
foreach(_astia_sysfs_source IN LISTS ASTIA_SYSFS_SOURCES)
    get_filename_component(_astia_sysfs_name "${_astia_sysfs_source}" NAME_WE)
    set(_astia_sysfs_object
        "${CMAKE_CURRENT_BINARY_DIR}/${_astia_sysfs_name}.module.o")
    astia_add_module_object(
        OUTPUT "${_astia_sysfs_object}"
        SOURCE "${ASTIA_SYSFS_SOURCE_DIR}/${_astia_sysfs_source}"
        COMPILE_OPTIONS
            -std=c++20 -O2
            -ffreestanding -fno-builtin -fno-pic -fno-pie
            -fno-exceptions -fno-rtti -fno-threadsafe-statics
            -fno-stack-protector -fno-omit-frame-pointer -mno-red-zone
            -mcmodel=large -fno-asynchronous-unwind-tables
            -fno-use-cxa-atexit -DASTIA_MODULE_ET_REL=1
            -Wall -Wextra -Werror -pedantic
            "-I${ASTIA_KERNEL_SOURCE_DIR}/include"
            "-I${ASTIA_ARCH_INCLUDE_DIR}"
            "-I${ASTIA_SYSFS_SOURCE_DIR}"
        DEPENDS ${ASTIA_SYSFS_HEADERS}
        COMMENT "Compiling sysfs module ${_astia_sysfs_source}")
    list(APPEND ASTIA_SYSFS_OBJECTS "${_astia_sysfs_object}")
endforeach()

set(ASTIA_SYSFS_OBJECT "${CMAKE_CURRENT_BINARY_DIR}/sysfs.km")
if(NOT CMAKE_LINKER)
    find_program(ASTIA_SYSFS_LINKER NAMES ld.lld ld)
else()
    set(ASTIA_SYSFS_LINKER "${CMAKE_LINKER}")
endif()
add_custom_command(
    OUTPUT "${ASTIA_SYSFS_OBJECT}"
    COMMAND "${ASTIA_SYSFS_LINKER}" -r ${ASTIA_SYSFS_OBJECTS}
            -o "${ASTIA_SYSFS_OBJECT}"
    COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/../tests/check-imports.sh"
            "${ASTIA_SYSFS_OBJECT}"
    DEPENDS ${ASTIA_SYSFS_OBJECTS}
            "${CMAKE_CURRENT_SOURCE_DIR}/../tests/check-imports.sh"
    COMMENT "Linking sysfs loadable module"
    VERBATIM)
add_custom_target(sysfs_module ALL DEPENDS "${ASTIA_SYSFS_OBJECT}")

set(ASTIA_SYSFS_UNIT "${CMAKE_CURRENT_BINARY_DIR}/sysfs_model_unit")
add_executable(sysfs_model_unit EXCLUDE_FROM_ALL
    "${ASTIA_SYSFS_SOURCE_DIR}/sysfs_model.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../tests/sysfs_model_test.cpp")
target_compile_features(sysfs_model_unit PRIVATE cxx_std_20)
target_compile_options(sysfs_model_unit PRIVATE
    -Wall -Wextra -Werror -pedantic
    "-I${ASTIA_SYSFS_SOURCE_DIR}")
add_custom_target(sysfs_host_unit ALL DEPENDS sysfs_model_unit)

if(BUILD_TESTING)
    add_test(NAME sysfs_model_unit COMMAND sysfs_model_unit)
endif()
