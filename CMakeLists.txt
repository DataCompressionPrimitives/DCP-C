cmake_minimum_required(VERSION 3.16)

project(DCP-C VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(DCP_BUILD_TESTS "Build DCP-C tests" ON)
option(DCP_BUILD_EXAMPLES "Build DCP-C examples" ON)
option(DCP_STRICT_C89 "Require strict C89 compiler flags" OFF)
option(DCP_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DCP_ENABLE_COVERAGE "Enable coverage instrumentation" OFF)
option(DCP_ENABLE_FUZZING "Build libFuzzer harnesses" OFF)
option(DCP_ENABLE_CUDA "Build the CUDA host/device compile smoke test" OFF)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(DCP_SOURCES
    src/status.c
    src/allocator.c
    src/version.c
    src/io/byte_array.c
    src/io/stream.c
    src/io/bit_input.c
    src/io/bit_output.c
    src/io/metrics.c
    src/util/integer_util.c
    src/primitives/boolean.c
    src/primitives/unsigned_integer.c
    src/primitives/integer.c
    src/primitives/unary_integer.c
    src/primitives/elias_gamma.c
    src/primitives/elias_delta.c
    src/primitives/elias_omega.c
    src/primitives/golomb.c
    src/primitives/gamma_golomb.c
    src/primitives/rice.c
    src/primitives/exponential_golomb.c
    src/primitives/adaptive_rice.c
    src/primitives/base128_varint.c
)

if(DCP_STRICT_C89)
    if(MSVC)
        message(STATUS "DCP_STRICT_C89: MSVC has no C89 mode flag; warnings remain enabled")
    else()
        add_compile_options(-std=c89 -pedantic-errors -Wall -Wextra -Werror)
    endif()
endif()

if(DCP_ENABLE_SANITIZERS)
    if(MSVC)
        message(WARNING "DCP_ENABLE_SANITIZERS is not supported with MSVC")
    else()
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

if(DCP_ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(--coverage)
        add_link_options(--coverage)
    else()
        message(WARNING "DCP_ENABLE_COVERAGE requires GCC or Clang")
    endif()
endif()

add_library(dcp ${DCP_SOURCES})
add_library(DCP::dcp ALIAS dcp)

if(WIN32 AND NOT MINGW)
    set_target_properties(dcp PROPERTIES OUTPUT_NAME "DCP" PREFIX "" SUFFIX ".LIB")
else()
    set_target_properties(dcp PROPERTIES OUTPUT_NAME "dcp")
endif()

target_include_directories(dcp
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

function(dcp_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

dcp_set_warnings(dcp)

add_executable(dcp_coverage_check tools/coverage_check.c)
dcp_set_warnings(dcp_coverage_check)

if(DCP_BUILD_TESTS)
    enable_testing()
    add_executable(dcp_tests tests/test_main.c)
    target_link_libraries(dcp_tests PRIVATE DCP::dcp)
    dcp_set_warnings(dcp_tests)
    add_test(NAME dcp_tests COMMAND dcp_tests)

    add_executable(dcp_primitive_tests tests/test_primitives.c)
    target_link_libraries(dcp_primitive_tests PRIVATE DCP::dcp)
    dcp_set_warnings(dcp_primitive_tests)
    add_test(NAME dcp_primitive_tests COMMAND dcp_primitive_tests)
endif()

if(DCP_BUILD_EXAMPLES)
    add_executable(dcp_basic examples/dcp_basic.c)
    target_link_libraries(dcp_basic PRIVATE DCP::dcp)
    dcp_set_warnings(dcp_basic)
endif()

if(DCP_ENABLE_FUZZING)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        add_executable(fuzz_bit_input fuzz/fuzz_bit_input.c)
        target_link_libraries(fuzz_bit_input PRIVATE DCP::dcp)
        target_compile_options(fuzz_bit_input PRIVATE -fsanitize=fuzzer,address,undefined)
        target_link_options(fuzz_bit_input PRIVATE -fsanitize=fuzzer,address,undefined)
    else()
        message(WARNING "DCP_ENABLE_FUZZING requires Clang with libFuzzer")
    endif()
endif()

if(DCP_ENABLE_CUDA)
    enable_language(CUDA)
    add_executable(dcp_cuda_smoke tests/cuda_smoke.cu)
    target_include_directories(dcp_cuda_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(dcp_cuda_smoke PROPERTIES CUDA_STANDARD 11 CUDA_STANDARD_REQUIRED ON)
endif()

install(TARGETS dcp
    EXPORT DCPTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT DCPTargets
    FILE DCPTargets.cmake
    NAMESPACE DCP::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DCP
)

configure_package_config_file(
    cmake/DCPConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/DCPConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DCP
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/DCPConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/DCPConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/DCPConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DCP
)

configure_file(dcp.pc.in ${CMAKE_CURRENT_BINARY_DIR}/dcp.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/dcp.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
