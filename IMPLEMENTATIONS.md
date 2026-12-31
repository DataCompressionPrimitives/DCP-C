# DCP-C Implementation Status

Status legend: **Done** means implemented and tested in this repository; **Planned** means part of
the DCP reference surface and queued for the next porting phases.

## Core and bit I/O

| Feature | Status | Header |
|---|---|---|
| Portability types and C89 macros | Done | `dcp/dcp_types.h` |
| Status and status strings | Done | `dcp/dcp_status.h` |
| Allocator hooks and default allocator | Done | `dcp/dcp_allocator.h` |
| Bit input (byte-array and callback) | Done | `dcp/io/bit_input.h`, `dcp/io/stream.h` |
| Bit output (byte-array and callback) | Done | `dcp/io/bit_output.h`, `dcp/io/stream.h` |
| Bit-stream metrics | Done | `dcp/io/metrics.h` |
| Bit utility helpers | Done | `dcp/util/bit_util.h` |

## Integer primitives

| Primitive | Status |
|---|---|
| UnsignedInteger / Integer / DcpBoolean | Planned |
| Base128Varint | Planned |
| UnaryInteger | Planned |
| EliasGamma / EliasDelta / EliasOmega | Planned |
| Golomb / GammaGolomb / Rice / AdaptiveRice | Planned |
| ExponentialGolomb / Fibonacci / EvenRodeh / Levenstein | Planned |
| Comma / Taboo / Escape / StartStop / BoldiVigna | Planned |
| BigUnsignedInteger / BigInteger / BigDecimal / Decimal | Planned |

## Codecs and containers

| Family | Status |
|---|---|
| RLE, MTF, Delta, Huffman, Canonical Huffman, Shannon-Fano | Planned |
| BWT, LZ77, LZW, Snappy, Zstandard subset, Brotli-style LZ77 | Planned |
| Arithmetic, Range, ANS, tANS, Adaptive Huffman, Tunstall | Planned |
| PPM, N-gram, ACB, CABAC, DMC, CTW | Planned |
| Arrays, tries, symbol tables, MapSerDe, ObjectSerDe, transforms | Planned |
| Columnar, signal, succinct, specialized, graphics, video, audio, radio, lossy | Planned |

## Tooling

| Check | Status |
|---|---|
| CTest unit tests | Done |
| Strict C89 CI | Done |
| Sanitizer CI | Done |
| Coverage CI | Done |
| libFuzzer harness | Done |
| Doxygen and GitHub Pages | Done |
| CUDA and HIP compile smoke tests | Done |
| OpenWatcom and DJGPP cross-compile checks | Done |
