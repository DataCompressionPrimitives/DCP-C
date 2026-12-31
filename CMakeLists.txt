cmake_minimum_required(VERSION 3.16)

project(DCP-C VERSION 0.5.0 LANGUAGES C)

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
    src/prim/biguint.c
    src/prim/bigint.c
    src/prim/bigdec.c
    src/prim/decimal.c
    src/codes/huffman.c
    src/codes/shanfan.c
    src/codes/canon.c
    src/codes/tunstall.c
    src/codes/bwt.c
    src/codes/lz.c
    src/codes/lzw.c
    src/codes/bpe.c
    src/cont/vops.c
    src/cont/array.c
    src/cont/iarray.c
    src/cont/sarray.c
    src/codes/xform.c
    src/codes/chain.c
    src/codes/graph.c
    src/codes/for.c
    src/codes/bss.c
    src/codes/alp.c
    src/codes/fsst.c
    src/codes/roaring.c
    src/util/crc.c
    src/util/sha.c
    src/codes/arith.c
    src/codes/range.c
    src/codes/ans.c
    src/codes/ians.c
    src/codes/tans.c
    src/codes/ahuff.c
    src/codes/snappy.c
    src/codes/zstd.c
    src/codes/brotli.c
    src/codes/dcb.c
    src/codes/dcz.c
    src/codes/dict.c
    src/sym/symbol.c
    src/sym/symtab.c
    src/sym/symmult.c
    src/sym/symiter.c
    src/sym/symseq.c
    src/sym/trie.c
    src/sym/strie.c
    src/obj/map.c
    src/obj/obj.c
    src/obj/text.c
    src/sig/dcpmath.c
    src/sig/fft.c
    src/sig/dct.c
    src/sig/dwt.c
    src/sig/mdct.c
    src/sig/hadam.c
    src/succ/rsel.c
    src/succ/wave.c
    src/succ/cquery.c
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

    add_executable(bigtests tests/big.c)
    target_link_libraries(bigtests PRIVATE DCP::dcp)
    dcp_set_warnings(bigtests)
    add_test(NAME bigtests COMMAND bigtests)

    add_executable(stattests tests/stat.c)
    target_link_libraries(stattests PRIVATE DCP::dcp)
    dcp_set_warnings(stattests)
    add_test(NAME stattests COMMAND stattests)

    add_executable(dicttests tests/dict.c)
    target_link_libraries(dicttests PRIVATE DCP::dcp)
    dcp_set_warnings(dicttests)
    add_test(NAME dicttests COMMAND dicttests)

    add_executable(conttests tests/cont.c)
    target_link_libraries(conttests PRIVATE DCP::dcp)
    dcp_set_warnings(conttests)
    add_test(NAME conttests COMMAND conttests)

    add_executable(coltests tests/col.c)
    target_link_libraries(coltests PRIVATE DCP::dcp)
    dcp_set_warnings(coltests)
    add_test(NAME coltests COMMAND coltests)

    add_executable(arithtests tests/arith.c)
    target_link_libraries(arithtests PRIVATE DCP::dcp)
    dcp_set_warnings(arithtests)
    add_test(NAME arithtests COMMAND arithtests)

    add_executable(dict2tests tests/dict2.c)
    target_link_libraries(dict2tests PRIVATE DCP::dcp)
    dcp_set_warnings(dict2tests)
    add_test(NAME dict2tests COMMAND dict2tests)

    add_executable(symtests tests/sym.c)
    target_link_libraries(symtests PRIVATE DCP::dcp)
    dcp_set_warnings(symtests)
    add_test(NAME symtests COMMAND symtests)

    add_executable(sigtests tests/sig.c)
    target_link_libraries(sigtests PRIVATE DCP::dcp)
    dcp_set_warnings(sigtests)
    add_test(NAME sigtests COMMAND sigtests)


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
