cmake_minimum_required(VERSION 3.16)

project(DCP-C VERSION 0.9.0 LANGUAGES C)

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
    src/codes/acb.c
    src/codes/cabac.c
    src/codes/ctw.c
    src/codes/dmc.c
    src/codes/ngram.c
    src/codes/ppm.c
    src/codes/token.c
    src/codes/morse.c
    src/codes/varicod.c
    src/codes/smaz.c
    src/codes/varname.c
    src/codes/prefix.c
    src/codes/match.c
    src/codes/dictsup.c
    src/spec/bgfind.c
    src/spec/cdchunk.c
    src/spec/colorfmt.c
    src/spec/evquad.c
    src/spec/keydec.c
    src/spec/percwgt.c
    src/spec/predflt.c
    src/spec/rollhash.c
    src/spec/shpbin.c
    src/spec/symplec.c
    src/spec/tscodec.c
    src/spec/wavegen.c
    src/iter/interlv.c
    src/iter/slurm.c
    src/iter/zziter.c
    src/loss/banding.c
    src/loss/bloomq.c
    src/loss/cluster.c
    src/loss/diffx.c
    src/loss/dimsamp.c
    src/loss/dynrange.c
    src/loss/eigsamp.c
    src/loss/exprng.c
    src/loss/fractal.c
    src/loss/groupq.c
    src/loss/hll.c
    src/loss/jlsketch.c
    src/loss/kvdelta.c
    src/loss/lossutil.c
    src/loss/matryq.c
    src/loss/orthblk.c
    src/loss/periodw.c
    src/loss/polyq.c
    src/loss/regress.c
    src/loss/scalarq.c
    src/loss/topkdel.c
    src/loss/ttpack.c
    src/loss/vecq.c
    src/gfx/bshape.c
    src/gfx/gslod.c
    src/gfx/meshpage.c
    src/gfx/mmindex.c
    src/gfx/morton3d.c
    src/gfx/octnorm.c
    src/gfx/octxform.c
    src/gfx/psd.c
    src/gfx/qspline.c
    src/gfx/shprobe.c
    src/gfx/splatt.c
    src/gfx/stquat.c
    src/gfx/stqxform.c
    src/gfx/texblk.c
    src/gfx/vtexmip.c
    src/gfx/xordelta.c
    src/media/aprs91.c
    src/media/facrvq.c
    src/media/flmgrn.c
    src/media/ft8crc.c
    src/media/ft8ldpc.c
    src/media/laplent.c
    src/media/lathyp.c
    src/media/latmod.c
    src/media/latres.c
    src/media/lattmp.c
    src/media/mathutil.c
    src/media/semrvq.c
    src/media/sinvoc.c
    src/media/xorfnt.c
    src/spec/quad.c
    src/spec/intra.c
    src/spec/motion.c
    src/spec/loopfil.c
    src/bit/bit.c
    src/bit/bitbuf.c
    src/util/entropy.c
    src/entropy/afmodel.c
    src/entropy/ansfreq.c
    src/entropy/aritheng.c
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

    add_executable(ctxtests tests/ctx.c)
    target_link_libraries(ctxtests PRIVATE DCP::dcp)
    dcp_set_warnings(ctxtests)
    add_test(NAME ctxtests COMMAND ctxtests)

    add_executable(spectests tests/spec.c)
    target_link_libraries(spectests PRIVATE DCP::dcp)
    dcp_set_warnings(spectests)
    add_test(NAME spectests COMMAND spectests)

    add_executable(losstests tests/loss.c)
    target_link_libraries(losstests PRIVATE DCP::dcp)
    dcp_set_warnings(losstests)
    add_test(NAME losstests COMMAND losstests)

    add_executable(gfxtests tests/gfx.c)
    target_link_libraries(gfxtests PRIVATE DCP::dcp)
    dcp_set_warnings(gfxtests)
    add_test(NAME gfxtests COMMAND gfxtests)

    add_executable(mediatests tests/media.c)
    target_link_libraries(mediatests PRIVATE DCP::dcp)
    target_include_directories(mediatests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    dcp_set_warnings(mediatests)
    add_test(NAME mediatests COMMAND mediatests)

    add_executable(videotests tests/video.c)
    target_link_libraries(videotests PRIVATE DCP::dcp)
    dcp_set_warnings(videotests)
    add_test(NAME videotests COMMAND videotests)

    add_executable(coretests tests/core.c)
    target_link_libraries(coretests PRIVATE DCP::dcp)
    dcp_set_warnings(coretests)
    add_test(NAME coretests COMMAND coretests)

    add_executable(fixturetests tests/fixture.c)
    target_link_libraries(fixturetests PRIVATE DCP::dcp)
    target_compile_definitions(fixturetests PRIVATE DCP_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    dcp_set_warnings(fixturetests)
    add_test(NAME fixturetests COMMAND fixturetests)

    add_executable(symcodectests tests/symcodec.c)
    target_link_libraries(symcodectests PRIVATE DCP::dcp)
    dcp_set_warnings(symcodectests)
    add_test(NAME symcodectests COMMAND symcodectests)



endif()

if(DCP_BUILD_EXAMPLES)
    function(dcp_add_example name)
        add_executable(${name} ${ARGN})
        target_link_libraries(${name} PRIVATE DCP::dcp)
        if(UNIX)
            target_link_libraries(${name} PRIVATE m)
        endif()
        dcp_set_warnings(${name})
    endfunction()

    dcp_add_example(dcpbasic examples/basic.c)
    dcp_add_example(dcphuffman examples/huffman.c)
    dcp_add_example(dcpcodecs examples/codecs.c)

    dcp_add_example(ex_codshow examples/core/codshow.c examples/core/exstream.c examples/core/exmetric.c)
    target_include_directories(ex_codshow PRIVATE examples/core)
    dcp_add_example(ex_dnacomp examples/dna/dnacomp.c examples/core/exstream.c)
    target_include_directories(ex_dnacomp PRIVATE examples/core)
    dcp_add_example(ex_mp3aud examples/media/mp3aud.c examples/core/exstream.c examples/core/exmetric.c)
    target_include_directories(ex_mp3aud PRIVATE examples/core)

    dcp_add_example(ex_png examples/image/pngmain.c examples/image/pngdec.c examples/image/pngwrt.c)
    target_include_directories(ex_png PRIVATE examples/image)
    dcp_add_example(ex_jpg examples/image/jpgshow.c examples/image/jpgenc.c)
    target_include_directories(ex_jpg PRIVATE examples/image)
    dcp_add_example(ex_jp2 examples/image/jp2show.c examples/image/jp2enc.c examples/core/exstream.c examples/core/exmetric.c)
    target_include_directories(ex_jp2 PRIVATE examples/image examples/core)
    dcp_add_example(ex_lvq examples/image/lvqimg.c examples/core/exmetric.c)
    target_include_directories(ex_lvq PRIVATE examples/core)

    dcp_add_example(ex_mp4 examples/video/mp4bp.c examples/video/mp4bpc.c)
    target_include_directories(ex_mp4 PRIVATE examples/video)
    dcp_add_example(ex_vvc examples/video/vvc.c examples/video/vvccodec.c)
    target_include_directories(ex_vvc PRIVATE examples/video)
    dcp_add_example(ex_nextgen examples/video/nextgen.c examples/video/mp4bpc.c examples/video/vvccodec.c)
    target_include_directories(ex_nextgen PRIVATE examples/video)
    dcp_add_example(ex_radio examples/radio/radio.c)
    dcp_add_example(ex_shdict examples/radio/shdict.c)

    dcp_add_example(ex_teapot examples/gfx/teapot.c examples/gfx/tpotobj.c)
    target_include_directories(ex_teapot PRIVATE examples/gfx)
    dcp_add_example(ex_tgraph examples/gfx/tgraph.c examples/gfx/tpotobj.c)
    target_include_directories(ex_tgraph PRIVATE examples/gfx)
    dcp_add_example(ex_splatlod examples/gfx/splatlod.c examples/gfx/tpsplats.c examples/gfx/tpotobj.c)
    target_include_directories(ex_splatlod PRIVATE examples/gfx)
    dcp_add_example(ex_splatfnt examples/gfx/splatfnt.c examples/gfx/tpsplats.c examples/gfx/tpotobj.c)
    target_include_directories(ex_splatfnt PRIVATE examples/gfx)
    dcp_add_example(ex_eventcam examples/gfx/eventcam.c)
    dcp_add_example(ex_ttcoord examples/learned/ttcoord.c)
    dcp_add_example(ex_siren examples/learned/siren.c)
endif()

if(DCP_ENABLE_FUZZING)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        add_executable(fuzzbit fuzz/fuzzbit.c)
        target_link_libraries(fuzzbit PRIVATE DCP::dcp)
        target_compile_options(fuzzbit PRIVATE -fsanitize=fuzzer,address,undefined)
        target_link_options(fuzzbit PRIVATE -fsanitize=fuzzer,address,undefined)

        add_executable(fuzzdec fuzz/fuzzdec.c)
        target_link_libraries(fuzzdec PRIVATE DCP::dcp)
        target_compile_options(fuzzdec PRIVATE -fsanitize=fuzzer,address,undefined)
        target_link_options(fuzzdec PRIVATE -fsanitize=fuzzer,address,undefined)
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
