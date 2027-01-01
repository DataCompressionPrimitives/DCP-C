# Changelog

All notable changes to DCP-C are documented in this file.

## 1.0.0

- Stable 1.0 release of the complete C89 library, public API and multi-platform packages.
- Added Zig 0.17 `translate-c` consumer CI alongside the Zig 0.14 `@cImport` consumer.
- Documented both Zig integration paths and added Swift consumer verification on Windows.
- Verified the full build, tests, installed consumers and DOS, Linux, macOS and Windows packages.

## 0.9.0

- Added Morse, Varicode, Smaz and VariableName codecs plus prefix/match/dictionary helpers.
- Added declaration-level Doxygen documentation across public headers.
- Expanded Swift and Zig integration checks to Huffman and fixtures.
- Added CUDA/HIP device test programs and compile-only CI checks.
- Raised coverage floors to 83% line / 70% branch.
- Added C fast paths for bit I/O, delta, RLE, MTF and stream codecs.
- Added shareable MTF helpers, portable device/OpenMP macros and a warp-cooperative CUDA MTF benchmark (about 4 GB/s on the reference GPU).
- Simplified the Unix and DOS makefiles; verified DOS builds with Open Watcom wmake inference rules and the DOS consumer example.

## 0.8.0

- Ported the full Java example suite to C examples.
- Expanded fixtures and added fixture-backed tests plus decode-path fuzzing corpora.
- Added complete Doxygen file/group documentation for all public headers and an API audit.
- Added CUDA/HIP device test programs and compile-only CI checks.
- Added example coverage to CMake builds.

## 0.7.0

- Added Quadtree, IntraPredictor, MotionPredictor and LoopFilter video primitives.
- Completed the remaining Java reference primitive families with tests and vectors.
- Added public Bit, BitBuffer, EntropyUtil, AdaptiveFrequencyModel, AnsFrequencyTable and ArithmeticCodingEngine helpers.
- Populated shared fixture corpus, added decode-path fuzzer and lowered CMake requirement to 3.13.

## 0.6.0

- Added PPM, N-gram, ACB, CABAC, DMC, CTW and token arithmetic codecs.
- Added specialized time-series, predictive/dedup, iterator, lossy/tensor, graphics and media/radio/latent primitives.
- Added broad vector, tolerance, malformed-input and boundary tests.
- Expanded CTest coverage to 18 suites.

## 0.5.0

- Added Arithmetic, Range, ANS, interleaved ANS, tANS and Adaptive Huffman codecs.
- Added Snappy, Zstandard subset, Brotli-style LZ77, DCB/DCZ shared-dictionary framing and transport helpers.
- Added symbols, symbol tables, tries, MapSerDe, ObjectSerDe and TextCodec.
- Added FFT, DCT, DWT, MDCT, Hadamard, rank/select, wavelet tree and compressed query support.
- Added tests, vectors and native consumer smoke coverage.

## 0.4.0

- Added big integer/decimal primitives (BigUnsignedInteger, BigInteger, BigDecimal, Decimal).
- Added Huffman, Canonical Huffman, Shannon-Fano and Tunstall codecs.
- Added BWT, LZ77, LZW and BPE codecs.
- Added Array, IndexedArray, SparseArray and transform composition primitives.
- Added Frame-of-Reference, ByteStreamSplit, ALP, FSST, RoaringBitmap, CRC and SHA-256.
- Added tests, vectors and native-language consumer smoke coverage.

## 0.3.0

- Added Run-Length, Move-to-Front, Stream Delta and Delta codecs.
- Added codec tests and updated implementation status.

## 0.2.0

- Added Fibonacci, Even-Rodeh, Levenstein, Comma, Taboo, Escape, Start-Stop and Boldi-Vigna integer primitives.
- Added Linux release builds for x86, x86_64, aarch64, arm, ppc64le, riscv32 and riscv64.
- Renamed license file to `LICENSE.md` and kept 8.3-safe source/header paths.
- Improved release packaging with versioned folders containing docs, examples and Markdown files.

## 0.1.0

- Initial consumable release: `libdcp.a` for Unix/MinGW and `DCP.LIB` for Windows/DOS.
- C portability layer, status/allocator APIs and bit input/output streams with metrics.
- Fixed-width and variable-length integer primitives with golden-vector tests.
- Consumer examples for direct `-ldcp`, CMake `find_package(DCP)`, pkg-config and DOS linking.
- CTest suite, Doxygen configuration, libFuzzer harness and CI/CD workflows.
