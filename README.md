# Data Compression Primitives (DCP) for C

[![CI](https://github.com/DataCompressionPrimitives/DCP-C/actions/workflows/ci.yml/badge.svg)](https://github.com/DataCompressionPrimitives/DCP-C/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](https://datacompressionprimitives.github.io/DCP-C/license.html)

**DCP-C** is the C implementation of the Data Compression Primitives project. It provides a
consistent bit-stream API, variable-length integer codes, and compression codecs behind opaque
`DCP_` types and `DCP_Status` returns.

## Status

This repository currently contains the portability layer, status and allocator APIs, and the first
bit-stream implementation with tests, examples, documentation, fuzzing hooks and CI. Primitive and
codec families are being ported incrementally. See
[implementation status](https://datacompressionprimitives.github.io/DCP-C/implementations.html)
for the current list.

## Quick start

```c
#include <dcp/dcp.h>

DCP_BitOutput *output;
DCP_BitInput *input;
dcpU32 value;
dcpU8 byte;

DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
DCP_BitOutputWriteBits(output, 3, 5);
DCP_BitOutputWriteBits(output, 10, 0x2AA);
DCP_BitOutputFlushBits(output);

DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                            DCP_BitOutputSize(output));
DCP_BitInputReadBits(input, 3, &value);
DCP_BitInputReadByte(input, &byte);

DCP_DestroyBitInput(input);
DCP_DestroyBitOutput(output);
```

## Build and test

Requirements: a C89 compiler, CMake 3.16+ for the modern build, and optionally `make`,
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

## Documentation

| Resource | Link |
|---|---|
| Documentation home | [DCP-C documentation](https://datacompressionprimitives.github.io/DCP-C/) |
| Developer guide | [Developing DCP-C](https://datacompressionprimitives.github.io/DCP-C/develop.html) |
| Implementation status | [Implementation status](https://datacompressionprimitives.github.io/DCP-C/implementations.html) |
| License | [MIT license](https://datacompressionprimitives.github.io/DCP-C/license.html) |

## License

MIT; see the [MIT license](https://datacompressionprimitives.github.io/DCP-C/license.html).
