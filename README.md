# Data Compression Primitives (DCP) for C

[![CI](https://github.com/DataCompressionPrimitives/DCP-C/actions/workflows/ci.yml/badge.svg)](https://github.com/DataCompressionPrimitives/DCP-C/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](https://datacompressionprimitives.github.io/DCP-C/license.html)

**DCP-C** is the C implementation of the Data Compression Primitives project. It provides a
consistent bit-stream API, variable-length integer codes, and compression codecs behind opaque
`DCP_` types and `DCP_Status` returns.

## Status

DCP-C currently includes:

- C89 portability layer, allocator/status APIs, byte-array/callback bit streams and metrics
- Fixed-width, variable-length, big integer and decimal primitives
- RLE, MTF, Delta, Stream Delta, Huffman, Canonical Huffman, Shannon-Fano, Tunstall, BWT, LZ77,
  LZW and BPE codecs
- Array, IndexedArray, SparseArray and transform composition primitives
- Frame-of-Reference, ByteStreamSplit, ALP, FSST, RoaringBitmap, CRC and SHA-256
- DOS 8.3-safe public/source paths and native C, Zig, Swift, CUDA and HIP consumer examples
- Portable releases for Linux, macOS, Windows and DOS

The full Java reference primitive, codec, example and documentation surface is ported. See
[implementation status](https://datacompressionprimitives.github.io/DCP-C/md_IMPLEMENTATIONS.html)
for the exact list.

## Quick start

```c
#include <dcp/dcp.h>

#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text;
    dcpSize inputLength;
    dcpSize compressedLength;
    DCP_BitInput *input;
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_Status status;

    text = "compression primitives";
    inputLength = (dcpSize)strlen(text);

    if (DCP_CreateByteArrayBitInput(&input, (const dcpU8 *)text, inputLength) != DCP_OK)
    {
        return 1;
    }
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        return 1;
    }
    status = DCP_HuffmanEncode(encoded, input, inputLength);
    DCP_DestroyBitInput(input);
    if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    compressedLength = DCP_BitOutputSize(encoded);

    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded), compressedLength) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    status = DCP_HuffmanDecode(input, decoded, inputLength);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);
    if (status != DCP_OK || DCP_BitOutputFlushBits(decoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(decoded);
        return 1;
    }
    if (DCP_BitOutputSize(decoded) != inputLength ||
        memcmp(DCP_BitOutputData(decoded), text, inputLength) != 0)
    {
        DCP_DestroyBitOutput(decoded);
        return 1;
    }
    DCP_DestroyBitOutput(decoded);

    printf("compression primitives: %u -> %u bytes\n", (unsigned int)inputLength,
           (unsigned int)compressedLength);
    return 0;
}
```

This prints `compression primitives: 22 -> 25 bytes` and matches the wire output of the Java, Rust,
Python, Ruby, Go, JavaScript and C# implementations.

## Build and test

Requirements: a C89 compiler, CMake 3.13+ for the modern build, and optionally `make`,
`clang-format`, `clang-tidy`, `lcov`/`gcov`, Doxygen, CUDA/HIP and a DOS cross-compiler.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DDCP_BUILD_TESTS=ON -DDCP_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build --output-on-failure

# Strict C89 check with GCC or Clang
cmake -B build-c89 -DDCP_STRICT_C89=ON -DCMAKE_C_FLAGS="-std=c89 -pedantic-errors"
cmake --build build-c89
ctest --test-dir build-c89 --output-on-failure
```

The portable make build is also available:

```bash
make test
make example
```

## Consuming the library

Installed packages use the canonical static archive names:

- Unix and MinGW: `lib/libdcp.a`; link with `-ldcp`.
- Windows MSVC and DOS/OpenWatcom: `lib/DCP.LIB` (8.3 name).

Install from source and link the consumer example:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/your/prefix
cmake --build build
cmake --build build --target install

cc -I/your/prefix/include -std=c89 -pedantic -Wall -Wextra \
   examples/consumer/consumer.c -L/your/prefix/lib -ldcp -o consumer
./consumer
```

Or use the installed CMake package:

```bash
cmake -S examples/consumer -B consumer-build -DCMAKE_PREFIX_PATH=/your/prefix
cmake --build consumer-build
./consumer-build/consumer
```

The `make` build also supports `make install PREFIX=/your/prefix`; see
[examples/consumer/README.md](https://github.com/DataCompressionPrimitives/DCP-C/blob/main/examples/consumer/README.md) for Windows and DOS linking details.

## Native language examples

The installed C library can be called from other languages without wrappers. Smoke examples live in
`examples/zig`, `examples/swift`, `tests/cuda.cu` and `tests/hip.cpp`; CUDA/HIP compile and link
against `libdcp.a` while Zig and Swift import the public `dcp/dcp.h` facade.

```bash
# Zig 0.14 (@cImport)
zig build-exe examples/zig/main.zig -I/your/prefix/include -L/your/prefix/lib -ldcp -lc

# Zig 0.17+ (translate-c)
zig translate-c -I/your/prefix/include /your/prefix/include/dcp/dcp.h > examples/zig/dcp.zig
zig build-exe examples/zig/main_translate.zig -L/your/prefix/lib -ldcp -lc

# Swift (macOS)
swiftc -I examples/swift -I /your/prefix/include -L /your/prefix/lib -ldcp \
  examples/swift/main.swift -o dcp-swift
```

## Tooling

| Tool / check | Details |
|---|---|
| CMake + CTest | Release/debug builds and nine test suites |
| Strict C89 | GCC and Clang with `-std=c89 -pedantic-errors -Wall -Wextra -Werror` |
| musl | `musl-gcc` build |
| Windows | MSVC and MinGW/MSYS2 builds |
| macOS | Clang universal x86_64 + arm64 build |
| Sanitizers | AddressSanitizer + UndefinedBehaviorSanitizer |
| Coverage | C `covcheck` tool with line/branch floors |
| Fuzzing | libFuzzer harness in `fuzz/fuzzbit.c` |
| DOS | OpenWatcom 16-bit and DJGPP 32-bit compile checks, `DCP.LIB` |
| Linux cross builds | Zig for x86, x86_64, aarch64, arm, ppc64le, riscv32, riscv64 |
| GPU consumers | CUDA `nvcc` and HIP `hipcc` compile/link smokes |
| Language consumers | Zig `@cImport` and Swift module-map smoke tests |
| Documentation | Doxygen + GitHub Pages |

Project tooling is C-based where practical (`tools/covcheck.c`) so the repository can bootstrap
without Python.

## Release archives

Each release archive extracts to a versioned folder such as `dcp-v1.0.0-windows-x64/` with a
self-contained layout:

```text
dcp-v1.0.0-linux-x86_64/
  include/          public headers
  lib/              libdcp.a (Unix/MinGW) or DCP.LIB (Windows/DOS)
  docs/             generated HTML documentation
  examples/         consumer examples
  README.md
  DEVELOP.md
  IMPLEMENTATIONS.md
  CHANGELOG.md
  LICENSE.md
```

Release archives are named `dcp-v1.0.0-<os>-<arch>` for Linux x86_64, x86, aarch64, arm,
ppc64le, riscv32 and riscv64; macOS universal (x86_64 + arm64); Windows x64/x86/arm64; and DOS x86.

## Documentation

| Resource | Link |
|---|---|
| Documentation home | [DCP-C documentation](https://datacompressionprimitives.github.io/DCP-C/) |
| Developer guide | [Developing DCP-C](https://datacompressionprimitives.github.io/DCP-C/md_DEVELOP.html) |
| Implementation status | [Implementation status](https://datacompressionprimitives.github.io/DCP-C/md_IMPLEMENTATIONS.html) |
| License | [MIT license](https://datacompressionprimitives.github.io/DCP-C/license.html) |

## License

MIT; see the [MIT license](https://datacompressionprimitives.github.io/DCP-C/license.html).

