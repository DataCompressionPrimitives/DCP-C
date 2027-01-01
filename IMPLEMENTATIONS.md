# DCP-C Implementation Status

Status legend: **Done** means implemented and tested in this repository; **Planned** means part of
the DCP reference surface and queued for the next porting phases.

## Core and bit I/O

| Feature | Status | Header |
|---|---|---|
| Portability types and C89 macros | Done | `dcp/types.h` |
| Status and status strings | Done | `dcp/status.h` |
| Allocator hooks and default allocator | Done | `dcp/alloc.h` |
| Bit input (byte-array and callback) | Done | `dcp/io/bitin.h`, `dcp/io/stream.h` |
| Bit output (byte-array and callback) | Done | `dcp/io/bitout.h`, `dcp/io/stream.h` |
| Bit-stream metrics | Done | `dcp/io/metrics.h` |
| Bit utility helpers | Done | `dcp/util/bitutil.h` |
| ZigZag 32/64-bit mappings | Done | `dcp/util/zigzag.h` |
| Bit, BitBuffer, EntropyUtil, AdaptiveFrequencyModel, AnsFrequencyTable, ArithmeticCodingEngine | Done | `dcp/bit/`, `dcp/util/entropy.h`, `dcp/entropy/` |
| Full Java example suite | Done | `examples/` |
| Shared fixture corpus | Done | `tests/fixtures/` |
| Decode-path libFuzzer harness + corpus | Done | `fuzz/fuzzdec.c`, `fuzz/corpus/` |
| Doxygen public header docs + audit | Done | `docs/AUDIT.md` |
| CUDA/HIP device test programs | Done | `tests/cudadev.cu`, `tests/hipdev.cpp` |

## Integer primitives

| Primitive | Status |
|---|---|
| UnsignedInteger / Integer / Boolean | Done |
| Base128Varint (unsigned and signed/ZigZag) | Done |
| UnaryInteger | Done |
| EliasGamma / EliasDelta / EliasOmega | Done |
| Golomb / GammaGolomb / Rice / AdaptiveRice | Done |
| ExponentialGolomb | Done |
| Fibonacci / EvenRodeh / Levenstein | Done |
| Comma / Taboo / Escape / StartStop / BoldiVigna | Done |
| BigUnsignedInteger / BigInteger / BigDecimal / Decimal | Done |

## Codecs and containers

| Family | Status |
|---|---|
| RLE, MTF, Delta, Stream Delta | Done |
| Huffman, Canonical Huffman, Shannon-Fano, Tunstall | Done |
| BWT, LZ77, LZW, BPE | Done |
| Morse, Varicode, Smaz, VariableName, Prefix support, LZ77 match finder, dictionary support | Done |
| Snappy, Zstandard subset, Brotli-style LZ77, DCB/DCZ shared dictionary | Done |
| Arithmetic, Range, ANS, interleaved ANS, tANS, Adaptive Huffman | Done |
| PPM, N-gram, ACB, CABAC, DMC, CTW, token arithmetic | Done |
| Arrays (Array, IndexedArray, SparseArray) and transform composition | Done |
| Tries, symbol tables, MapSerDe, ObjectSerDe, TextCodec | Done |
| Frame-of-Reference, ByteStreamSplit, ALP, FSST, RoaringBitmap, CRC, SHA-256 | Done |
| FFT, DCT, DWT, MDCT, Hadamard, rank/select, wavelet tree, compressed queries | Done |
| Specialized, graphics, video, audio, radio, lossy, latent/tensor families | Done |
| Video prediction/filter primitives (Quadtree, IntraPredictor, MotionPredictor, LoopFilter) | Done |

## Tooling

| Check | Status |
|---|---|
| CTest unit tests | Done |
| Strict C89 CI | Done |
| C coverage checker | Done |
| Sanitizer CI | Done |
| Coverage CI | Done |
| libFuzzer harness | Done |
| Doxygen and GitHub Pages | Done |
| CUDA and HIP compile/link smoke tests | Done |
| Zig cImport native consumer | Done |
| Swift module-map native consumer | Done |
| Linux cross-architecture Zig builds | Done |
| Versioned release archives with docs/examples | Done |
| OpenWatcom and DJGPP cross-compile checks | Done |
