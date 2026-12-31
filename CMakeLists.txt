cmake_minimum_required(VERSION 3.16)

project(DCP-C VERSION 0.3.0 LANGUAGES C)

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
    src/alloc.c
    src/version.c
    src/io/bytearr.c
    src/io/stream.c
    src/io/bitin.c
    src/io/bitout.c
    src/io/metrics.c
    src/util/intutil.c
    src/prim/boolean.c
    src/prim/unsigned.c
    src/prim/integer.c
    src/prim/unary.c
    src/prim/elias/gamma.c
    src/prim/elias/delta.c
    src/prim/elias/omega.c
    src/prim/golomb.c
    src/prim/ggolomb.c
    src/prim/rice.c
    src/prim/exp.c
    src/prim/adaptive.c
    src/prim/varint.c
    src/prim/fib.c
    src/prim/evenrode.c
    src/prim/leven.c
    src/prim/comma.c
    src/prim/taboo.c
    src/prim/escape.c
    src/prim/startstp.c
    src/prim/boldi.c
    src/codes/rle.c
    src/codes/mtf.c
    src/codes/sdelta.c
    src/codes/delta.c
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

add_executable(covcheck tools/covcheck.c)
dcp_set_warnings(covcheck)

if(DCP_BUILD_TESTS)
    enable_testing()
    add_executable(dcptests tests/main.c)
    target_link_libraries(dcptests PRIVATE DCP::dcp)
    dcp_set_warnings(dcptests)
    add_test(NAME dcptests COMMAND dcptests)

    add_executable(primtests tests/prim.c)
    target_link_libraries(primtests PRIVATE DCP::dcp)
    dcp_set_warnings(primtests)
    add_test(NAME primtests COMMAND primtests)

    add_executable(moretests tests/more.c)
    target_link_libraries(moretests PRIVATE DCP::dcp)
    dcp_set_warnings(moretests)
    add_test(NAME moretests COMMAND moretests)

    add_executable(codetests tests/codes.c)
    target_link_libraries(codetests PRIVATE DCP::dcp)
    dcp_set_warnings(codetests)
    add_test(NAME codetests COMMAND codetests)
endif()

if(DCP_BUILD_EXAMPLES)
    add_executable(dcpbasic examples/basic.c)
    target_link_libraries(dcpbasic PRIVATE DCP::dcp)
    dcp_set_warnings(dcpbasic)

    add_executable(dcpcodecs examples/codecs.c)
    target_link_libraries(dcpcodecs PRIVATE DCP::dcp)
    dcp_set_warnings(dcpcodecs)
endif()

if(DCP_ENABLE_FUZZING)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        add_executable(fuzzbit fuzz/fuzzbit.c)
        target_link_libraries(fuzzbit PRIVATE DCP::dcp)
        target_compile_options(fuzzbit PRIVATE -fsanitize=fuzzer,address,undefined)
        target_link_options(fuzzbit PRIVATE -fsanitize=fuzzer,address,undefined)
    else()
        message(WARNING "DCP_ENABLE_FUZZING requires Clang with libFuzzer")
    endif()
endif()

if(DCP_ENABLE_CUDA)
    enable_language(CUDA)
    add_executable(dcp_cuda_smoke tests/cuda.cu)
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
