# Developing DCP-C

This document describes the architecture, portability rules, repository layout, build and test
workflow, documentation, coverage, fuzzing, CI/CD, and release process for the C implementation of
Data Compression Primitives.

## Goals and compatibility contract

DCP-C is a pure C89 library built around the same three ideas as the other ports:

1. Everything is a bit stream. Primitives and codecs work on caller-provided `DCP_BitInput` and
   `DCP_BitOutput` objects.
2. Codecs receive an explicit immutable hint (commonly a length, sometimes a richer struct).
3. Code stays readable and debuggable. Header-only only for tiny primitives; full codecs and big
   integers live in normal `.c` files. No function pointers in hot loops. Internal variables use
   camelCase.

The compatibility contract is deliberately conservative:

- **Language:** ISO C89 (C90) for the library, public headers, tests and examples. GCC/Clang builds
  are checked with `-std=c89 -pedantic-errors`. Do not use C99 or later features in the core.
- **C++/CUDA compatibility:** public headers must also compile as C++ with `extern "C"` guards so
  they can be included from modern CUDA host and device code. Device-callable primitives use
  caller-provided memory and must not require the host C runtime.
- **Old Unix:** no POSIX-only APIs, no compiler extensions required, no `stdint.h`, no
  `stdbool.h`, no `long long` in the portable path, and no assumptions about `int` being 32 bits.
- **DOS and 16-bit targets:** the core avoids large stack objects, assumes only an 8-bit byte, uses
  explicit-length buffers, and keeps all allocation behind allocator hooks so DOS large/huge model
  builds can supply far/huge memory where needed.
- **Wire compatibility:** the Java implementation is the reference for formats, hints, constants
  and golden vectors. A C implementation is not complete until it matches the shared fixtures.

## Repository layout

Public headers mirror the source tree and use nested family directories. The include root is
`include/`; consumers include headers through the `dcp/` namespace, for example:

```c
#include <dcp/dcp.h>
#include <dcp/codes/golomb/delta.h>
#include <dcp/codes/statistical/huffman.h>
```

```text
DCP-C/
|-- CMakeLists.txt
|-- Makefile                       # portable POSIX make build
|-- Makefile.dos                   # OpenWatcom/Borland-style DOS build
|-- cmake/DCPConfig.cmake.in
|-- dcp.pc.in
|-- include/dcp/                   # public headers (mirrors src/)
|   |-- dcp.h                      # facade
|   |-- types.h                    # fixed-width, size, bool and portability types
|   |-- status.h                   # DCP_Status and error strings
|   |-- alloc.h                    # host allocator hooks
|   |-- io/
|   |   |-- bitin.h
|   |   |-- bitout.h
|   |   |-- bytearr.h
|   |   |-- stream.h
|   |   `-- metrics.h
|   |-- prim/
|   |   |-- integer.h
|   |   |-- unsigned.h
|   |   |-- boolean.h
|   |   |-- varint.h
|   |   |-- elias/
|   |   |   |-- gamma.h
|   |   |   |-- delta.h
|   |   |   `-- omega.h
|   |   |-- golomb.h
|   |   |-- gamma.h
|   |   |-- rice.h
|   |   |-- exp.h
|   |   |-- adaptive.h
|   |   `-- ...
|   |-- codes/
|   |   |-- golomb/
|   |   |   |-- delta.h
|   |   |   |-- golomb.h
|   |   |   |-- rice.h
|   |   |   `-- ...
|   |   |-- statistical/
|   |   |   |-- huffman.h
|   |   |   |-- canonical_huffman.h
|   |   |   |-- arithmetic.h
|   |   |   |-- range.h
|   |   |   |-- ans.h
|   |   |   `-- ...
|   |   |-- dictionary/
|   |   |   |-- lz.h
|   |   |   |-- lzw.h
|   |   |   |-- bwt.h
|   |   |   |-- mtf.h
|   |   |   `-- ...
|   |   `-- ...
|   `-- util/
|       |-- bit_util.h
|       |-- zigzag.h
|       `-- ...
|-- src/
|   |-- internal/                  # private headers (not installed)
|   |-- io/
|   |-- prim/
|   |-- cont/
|   |-- codes/
|   `-- util/
|-- tests/
|   |-- CMakeLists.txt
|   `-- fixtures/                  # shared golden vectors
|-- fuzz/                          # libFuzzer harnesses
|-- tools/                         # C developer tools (coverage checker)
|-- examples/
|-- docs/
|-- .github/workflows/
|-- DEVELOP.md
|-- IMPLEMENTATIONS.md
|-- README.md
`-- LICENSE.md
```

A family directory is added only when it contains real headers. Do not flatten a nested family
into a single catch-all header; keep the nested path so the public tree stays reviewable and
matches the Java/Rust family structure. Every public header must be self-contained: including it
alone must compile in C89 and C++ mode.

## Portability and C89 rules

These rules are enforced in review and in the strict C89 CI job.

- Use `/* ... */` comments only. `//` comments are not C89.
- Declare all local variables at the start of a block. Do not mix declarations and statements.
- Do not use `for (int i = 0; ...)`; declare the loop variable before the loop.
- Do not use `stdint.h`, `stdbool.h`, `inttypes.h`, `inline`, `restrict`, VLAs, compound literals,
  designated initializers, variadic macros, `_Generic`, `_Static_assert`, or C99 library functions.
- Include only freestanding-friendly headers in core code: `<stddef.h>`, `<limits.h>`,
  `<stdlib.h>` and `<string.h>` where the host runtime provides them. No `<stdio.h>`, `errno`,
  `unistd.h`, or platform socket/file APIs in the library core.
- Public and internal fixed-width names come from `types.h`: `dcpU8`, `dcpU16`, `dcpU32`,
  `dcpU64`, `dcpI8`, `dcpI16`, `dcpI32`, `dcpI64`, `dcpSize`, `dcpBool`, `DCP_TRUE`,
  `DCP_FALSE`, `DCP_NULL`.
- A byte is exactly 8 bits. If `CHAR_BIT != 8`, configuration must fail clearly rather than
  silently producing wrong wire data.
- `dcpU32` must be an unsigned type of at least 32 bits; `dcpU16` at least 16 bits; `dcpU8`
  exactly 8 bits. `dcpSize` is `size_t` on 32/64-bit hosts and may be a 32-bit length type on
  small DOS targets; public APIs accept explicit lengths rather than relying on pointer
  arithmetic overflow.
- **64-bit values:** use `dcpU64` everywhere. On compilers with a native 64-bit type, define it
  from the compiler's 64-bit unsigned type. On compilers without one, build with
  `DCP_EMULATE_U64=1`, where `dcpU64` is a two-limb `struct` and all 64-bit arithmetic goes
  through camelCase `dcpU64` helper functions. Do not use bare `unsigned long long` in public headers.
- Do not use C bitfields for wire formats or serialized layouts. Pack and unpack bytes explicitly.
- Never rely on unaligned loads, signed overflow, signed right shift of negative values, or
  strict-aliasing tricks. Use byte-wise load/store helpers for little-endian and big-endian fields.
- Check all size arithmetic before allocation or pointer movement. Use explicit `dcpSize`
  overflow helpers; never rely on `malloc(0)` returning non-null.
- Avoid `char` for numeric data; use `dcpU8`/`dcpU32` explicitly. String literals and source
  files stay ASCII so old compilers and DOS tools do not depend on a source charset.
- Use `DCP_STATIC_ASSERT(name, expr)` for compile-time checks (a C89 typedef-array macro), not
  `_Static_assert`.
- Use the portability macros in `types.h` for compiler-specific qualifiers:
  `DCP_INLINE`, `DCP_RESTRICT`, `DCP_API`, `DCP_HOST_DEVICE`, `DCP_DEVICE`, `DCP_BUFFER_PTR` and
  `DCP_FAR`/`DCP_HUGE` where a 16-bit target requires them. Their fallback definitions are empty or
  plain `static` so the C89 build never depends on an extension.
- Public headers are C++-compatible: explicit casts from `void *`, no C++ keywords as identifiers,
  and `DCP_BEGIN_EXTERN_C`/`DCP_END_EXTERN_C` guards.
- **DOS 8.3 paths:** every public header and source path component must fit 8.3 (for example
  `include/dcp/prim/elias/gamma.h` and `include/dcp/codes/golomb/delta.h`). Do not rely on LFN
  support or short-name aliases such as `DCPT~1.H`; plain DOS 8.3 must be able to include the
  headers and build the source tree.

### CUDA and device-code rules

- Modern CUDA is supported as an optional build/test target and as a consumer of the public
  headers. CUDA is not required to build the host C89 library.
- Device-callable code is marked with `DCP_HOST_DEVICE`; host-only allocation, destruction,
  `stdio`, `errno`, file I/O and `assert` are not device-callable.
- Device paths operate only on caller-provided buffers and workspace structs. No `malloc`, `free`,
  global mutable state or static scratch buffers may be used in device code.
- Codecs that need temporary memory expose a workspace-size query and an encode/decode function
  that accepts caller workspace; the host wrapper may allocate it with `DCP_Allocator`.
- Integer primitives and bit-stream views are designed to be device-callable. Streaming adapters
  that call host callbacks remain host-only.
- Keep device paths deterministic and avoid floating-point operations in integer codecs. Any
  floating-point primitive must document rounding and avoid host-only math library calls in device
  code.
- A CUDA compile smoke target includes the public headers from a `.cu` file and compiles both host
  and device code with `nvcc`; CI runs it when a CUDA toolkit is available.

### DOS and old-Unix rules

- Core code does not assume a flat 64 KiB address space. DOS builds use large/huge memory models;
  large buffers are passed through `DCP_BUFFER_PTR`/`DCP_HUGE`-qualified APIs where the compiler
  requires it. No core function puts a large temporary array on the stack.
- Do not assume `int` is 32 bits or that `size_t` can hold more than 64 KiB. Use `dcpU32` for
  format lengths and `dcpSize` for host buffer lengths, and validate conversions at API boundaries.
- Do not require `locale`, wide characters, `long double`, C99 math functions or POSIX threads.
- Test with a 16-bit `int` configuration where available and compile-check with OpenWatcom and
  Borland-style DOS toolchains. DOS runtime tests may run under DOSBox-X in CI or a scheduled job.
- Old Unix builds use the portable `Makefile`; CMake is the modern convenience build, not a
  requirement for every supported compiler.

## Naming conventions

Readability is the priority. The public namespace keeps the SDL-style `DCP_` prefix, but names
after that prefix are camelCase/PascalCase rather than snake_case:

- Public opaque and value types: `DCP_BitInput`, `DCP_BitOutput`, `DCP_Status`, `DCP_Allocator`,
  `DCP_BitStreamMetrics`. The single underscore after `DCP` is the namespace separator; it is not
  a word separator inside the type name.
- Prefer full words over cryptic abbreviations and never use Hungarian notation. Use
  `DCP_ByteArrayBitInput`, not `DCP_Byte_Array_Bit_Input`; use `DCP_SharedDictionaryHint`, not
  `DCP_Shared_Dictionary_Hint` or `DCP_SDHint`.
- Lowercase primitive aliases are camelCase: `dcpU8`, `dcpU16`, `dcpU32`, `dcpU64`, `dcpI8`,
  `dcpI16`, `dcpI32`, `dcpI64`, `dcpSize`, `dcpBool`. Do not add snake_case aliases such as
  `dcp_u32`; the camelCase name is the only spelling.
- Functions, parameters, fields and local variables are camelCase after their prefix:
  `DCP_BitInputReadBits`, `DCP_CreateByteArrayBitOutput`, `dcpBitInputRefill`, `inputLength`,
  `bitsWritten`.
- Macros, header guards and enum constants stay uppercase with underscores as word separators:
  `DCP_ERROR_INVALID_ARGUMENT`, `DCP_BIT_INPUT_CALLBACK`, `DCP_IO_BIT_INPUT_H`.
- Keep the namespace prefix underscore (`DCP_`) for SDL-style discoverability. Do not remove it to
  make `DCPBitInput`; the goal is to remove internal word-separating underscores, not the
  namespace separator.
- When in doubt, choose the name a caller can read aloud without decoding abbreviations. A short
  helper is better than a long acronym, and a descriptive type name is better than a compact one.

## API conventions

Public API is libSDL-style: `DCP_` prefix, opaque types, Create/Destroy pairs, and `DCP_Status`
returns. Internal implementation uses camelCase.

```c
DCP_Status DCP_CreateByteArrayBitInput(DCP_BitInput **out,
                                       const dcpU8 *data,
                                       dcpSize length);
void DCP_DestroyBitInput(DCP_BitInput *input);

DCP_Status DCP_HuffmanCodecEncode(DCP_BitOutput *output,
                                  DCP_BitInput *input,
                                  dcpSize inputLength);
```

- `DCP_Status` values include `DCP_OK`, `DCP_ERROR_INVALID_ARGUMENT`,
  `DCP_ERROR_OUT_OF_MEMORY`, `DCP_ERROR_TRUNCATED_INPUT`, `DCP_ERROR_MALFORMED_INPUT`,
  `DCP_ERROR_OVERFLOW`, `DCP_ERROR_BUFFER_TOO_SMALL`, `DCP_ERROR_UNSUPPORTED` and
  `DCP_ERROR_INTERNAL`. `DCP_StatusString` returns a static ASCII description.
- Create functions return a status and write the new object through an out pointer; they set the
  out pointer to `DCP_NULL` on failure. Destroy functions accept `DCP_NULL` as a no-op.
- Public objects are opaque. Callers do not depend on struct layout. All state is per object;
  there is no global mutable state, so independent objects can be used concurrently on hosts that
  support threading, and independently in CUDA threads.
- Hints are explicit and immutable for the duration of an operation. A missing or null hint is
  either rejected with `DCP_ERROR_INVALID_ARGUMENT` or has a documented default; never infer a
  hidden global hint.
- Validate public arguments at the boundary. On error, document whether output is unchanged or
  partially written; callers must not treat partial output as a valid stream.
- No function pointers in hot loops. Stream objects may hold a refill/flush callback, but bit
  reads and writes use direct state and macros/functions; callbacks run only at byte boundaries.
- Allocation is behind `DCP_Allocator` hooks. Library code does not call `malloc` directly.
  Host convenience constructors use the default allocator; device code uses workspace structs.

## Bit streams and codec contracts

`DCP_BitInput` and `DCP_BitOutput` are the universal contracts. Concrete implementations include
byte-array streams, buffered host streams, metrics wrappers, and device-memory views. Codecs accept
the abstract stream objects and an explicit hint.

- Byte codecs use a length hint: encode consumes exactly the hinted number of input bytes; decode
  produces exactly the hinted number of output bytes and rejects truncated or malformed input.
- Prefix and statistical codecs validate symbol counts, code lengths, table sizes and trailing
  bits before accepting a stream.
- Buffering codecs document their memory requirements and expose workspace sizing where they can
  run on CUDA or DOS without hidden allocation.
- All bit-order, padding and flush behavior is specified per codec and covered by golden vectors.

## Build and test

Requirements for the modern build: CMake 3.13+, a C89 compiler (GCC or Clang for the strict
check), and optionally `clang-format`, `clang-tidy`, `lcov`/`gcov`, Doxygen and a CUDA toolkit.

```bash
# Configure and build
cmake -B build -DCMAKE_BUILD_TYPE=Release -DDCP_BUILD_TESTS=ON -DDCP_BUILD_EXAMPLES=ON
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure

# Strict C89 compile and test
cmake -B build-c89 -DCMAKE_BUILD_TYPE=Debug -DDCP_STRICT_C89=ON \
  -DCMAKE_C_FLAGS="-std=c89 -pedantic-errors -Wall -Wextra -Werror"
cmake --build build-c89
ctest --test-dir build-c89 --output-on-failure

# Debug / sanitizer build
cmake -B build-asan -DCMAKE_BUILD_TYPE=Debug -DDCP_ENABLE_SANITIZERS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure

# Optional CUDA host/device smoke test
cmake -B build-cuda -DDCP_ENABLE_CUDA=ON -DDCP_BUILD_TESTS=ON
cmake --build build-cuda
ctest --test-dir build-cuda --output-on-failure
```

Portable make builds:

```bash
make CC=cc CFLAGS="-std=c89 -pedantic -Wall -Wextra" test
make -f Makefile.dos test
```

On Windows with a non-AnyCPU `Platform` variable, clear it or pass the appropriate generator
platform; CI runs native Windows builds with MSVC and MinGW.

## Formatting and lint

```bash
# Format (requires clang-format)
find include src tests examples fuzz -name '*.c' -o -name '*.h' | xargs clang-format -i

# Check
find include src tests examples fuzz -name '*.c' -o -name '*.h' | \
  xargs clang-format --dry-run --Werror

# Optional static analysis
clang-tidy -p build src/**/*.c include/dcp/**/*.h
```

A `.clang-format` file is checked in and matches the style used by the rest of the project. The
formatter must not introduce C99 syntax; the strict C89 build is the final authority.

## Testing strategy

Tests live under `tests/` and are registered with CTest. Every primitive and codec must have:

- Round-trip tests
- Empty, single-symbol, and all-byte-value cases
- Malformed / truncated input rejection
- Hint boundary and corrupted-input tests
- Known-answer vectors where a standard or Java reference vector exists
- A C++ include smoke test for public headers
- A device-compatible test or compile check for primitives marked `DCP_HOST_DEVICE`

Golden vectors shared with the other language ports live in `tests/fixtures/` and are asserted
byte-for-byte. Tests themselves stay C89-compatible; a small modern C/C++ harness may be used only
for libFuzzer and CUDA smoke builds.

Definition of done for a new primitive/codec:

- Implementation + public header in the correct nested family directory
- Focused tests (including at least one golden vector)
- Device/workspace notes where the implementation is CUDA-capable
- Docs updated (`README.md`, `IMPLEMENTATIONS.md`, and this file if the contract changed)
- Strict C89 build and `ctest` pass
- Coverage does not drop

## Coverage

```bash
cmake -B build-cov -DCMAKE_BUILD_TYPE=Debug -DDCP_ENABLE_COVERAGE=ON
cmake --build build-cov
ctest --test-dir build-cov --output-on-failure
lcov --capture --directory build-cov --output-file coverage.info --rc lcov_branch_coverage=1
lcov --extract coverage.info '*/src/*' --output-file coverage.info --rc lcov_branch_coverage=1
./build-cov/covcheck coverage.info --line 80 --branch 65
genhtml coverage.info --output-directory coverage-html
```

CI uploads the HTML report. The initial floor is 83% line and 70% branch coverage for library
sources; the floor is ratcheted upward as the surface grows and CI fails if coverage regresses.
The coverage checker is the C tool `tools/covcheck.c`; project tooling does not depend on
Python so the repository can bootstrap itself with a C compiler and CMake.
Coverage is a regression guard, not a reason to add meaningless tests.

## Fuzzing and security testing

The library is intended to be safe against malformed input. Fuzzing is part of the workflow.

Recommended setup (using libFuzzer via Clang):

```bash
# Build with fuzzing
CC=clang cmake -B build-fuzz -DCMAKE_BUILD_TYPE=Debug \
  -DDCP_ENABLE_FUZZING=ON -DCMAKE_C_FLAGS="-fsanitize=fuzzer,address,undefined"
cmake --build build-fuzz

# Run a fuzzer (example for Huffman)
./build-fuzz/fuzz/fuzz_huffman corpus/ -max_total_time=60
```

A small `fuzz/` directory contains harnesses that feed random bytes into public decode paths. CI
runs a short fuzz pass on every PR and a longer pass on the nightly schedule. AddressSanitizer and
UndefinedBehaviorSanitizer are enabled in the sanitizer CI job. Decode paths must reject
oversized counts and allocations before allocating, and must never read past the supplied input.

## Tooling and native-language smoke tests

The repository keeps developer tooling minimal and C-first:

- `tools/covcheck.c` parses lcov data and enforces line/branch coverage floors without Python.
- `examples/zig/checks.zig` holds the shared Zig integration checks; `examples/zig/main.zig` uses Zig
  0.14 `@cImport`, while `examples/zig/main_translate.zig` imports the `zig translate-c` output for
  Zig 0.17+. CI runs both the pinned 0.14.1 consumer and the 0.17.1 translate-c consumer.
- `examples/swift/{main.swift,shim.h,module.modulemap}` exposes `dcp/dcp.h` as a Swift module linked
  against `libdcp.a`; macOS CI builds and runs it.
- `tests/cuda.cu` and `tests/hip.cpp` call the C API from host code and link `libdcp.a`; CI builds
  the library, compiles, links and runs the CUDA smoke and links the HIP smoke.
- Linux cross builds use Zig `cc` to compile and link x86, x86_64, aarch64, arm, ppc64le, riscv32
  and riscv64 packages.

## Documentation

- Public headers use Doxygen-style comments.
- Generate HTML docs with:
  ```bash
  doxygen Doxyfile
  ```
- The generated site is published to GitHub Pages on tagged releases at
  `https://datacompressionprimitives.github.io/DCP-C/` alongside the main organization site.
- `README.md` contains the consumption snippets and must stay in sync with the CMake package and
  pkg-config file.
- `IMPLEMENTATIONS.md` is updated whenever a new primitive or codec is added.
- This file (`DEVELOP.md`) is updated when architecture, layout, testing or release behavior
  changes.
- Documentation and source files are ASCII; do not require UTF-8 source handling on old tools.

All documentation updates happen in the same commit as the code change.

## CI / CD

`.github/workflows/ci.yml` runs on Linux, macOS and Windows:

- Strict C89 builds with GCC and Clang (`-std=c89 -pedantic-errors -Wall -Wextra -Werror`)
- musl libc build with `musl-gcc`
- Linux cross-architecture compile/link for x86, aarch64, arm, ppc64le, riscv32 and riscv64
- macOS Clang build
- Windows MSVC and MinGW/MSYS2 builds
- AddressSanitizer + UndefinedBehaviorSanitizer job
- Coverage job (extracts library sources, enforces line/branch floors)
- Short libFuzzer pass
- `doxygen` docs build with accessible HTML entry pages
- 16-bit DOS OpenWatcom cross-compile
- 32-bit DOS DJGPP cross-compile
- CUDA `nvcc` host/device compile and link smoke in the NVIDIA CUDA devel image
- HIP `hipcc` host/device compile and link smoke in the ROCm devel image
- Zig 0.14 `@cImport` and Zig 0.17 `translate-c` native consumers linked against `libdcp.a`
- Swift module-map native consumer linked against `libdcp.a`

`.github/workflows/release.yml` is tag-driven (`v*.*.*`):

- Runs the full test suite and strict C89 check
- Builds and packages the library, headers, CMake package and pkg-config file
- Verifies the installed archive name (`libdcp.a` on Unix/MinGW, `DCP.LIB` on Windows/DOS)
  and compiles the `-ldcp` consumer example against the staged install
- Generates Doxygen HTML documentation and embeds it as `docs/` in every platform archive
- Ships `README.md`, `DEVELOP.md`, `IMPLEMENTATIONS.md`, `CHANGELOG.md`, `LICENSE.md` and examples
  at the root of every distribution folder
- Creates versioned archives `dcp-vX.Y.Z-<os>-<arch>` for Linux x86_64/x86/aarch64/arm/ppc64le/riscv32/riscv64,
  macOS universal, Windows x64/x86/arm64 and DOS x86, plus checksums
- Publishes the documentation site to GitHub Pages

## Branching and release workflow

Never develop directly on `main`.

1. Start from `develop` (`git checkout develop; git pull --ff-only`). Create a short-lived feature
   branch for a coherent primitive/codec batch; merge it into `develop` after local checks pass.
2. On `develop`, keep the strict C89 build, tests, examples, formatting and coverage gate green.
   Fix failures by amending/re-squashing the feature work rather than layering fix commits.
3. For a release, update version references in `CMakeLists.txt`, `dcp.pc.in`, `README.md`,
   `CHANGELOG.md` and `IMPLEMENTATIONS.md`.
4. Squash the release work into one commit on top of the previous release commit, with the
   version in the commit message. Force-push `develop` with lease and wait for the full CI matrix.
5. Push `main` to the verified `develop` commit, then create and push an annotated tag
   `vX.Y.Z`. Tags are immutable once published; if a release is wrong, bump the version and ship
   a new tag instead of moving an existing one.
6. Verify the tag workflow, release assets, documentation site and a consumer compile/link smoke
   test before announcing the release.

## Scope and known limitations

(To be filled in as the implementation progresses. Document any intentional subsets or deviations
from the Java reference here.)

The initial implementation phases are:

1. Portability layer, status/allocator, bit I/O, byte-array and host stream adapters.
2. Fixed-width and variable-length integer primitives with golden vectors.
3. Core codecs (RLE, MTF, delta, Huffman, canonical Huffman, BWT, LZ, LZW, arithmetic/range).
4. Arrays, symbols, objects, transforms, integrity and shared-dictionary helpers.
5. Columnar, signal, succinct, specialized, graphics, video, audio, radio and lossy families.
6. CUDA device smoke tests, DOS toolchain checks, fuzzing and documentation site.

Known intentional constraints at the start:

- The core is C89, so modern convenience features (inline functions, `restrict`, generic macros,
  standard fixed-width headers) are provided only through the portability layer.
- CUDA device support covers device-callable primitives and workspace-based codecs; host-only
  stream callbacks and allocators are not device-callable.
- DOS support targets large/huge memory models with explicit-length buffers; a DOS build does not
  promise a flat >64 KiB single allocation without the target compiler's huge-pointer support.
- Codecs that require temporary memory expose workspace sizing rather than hiding allocation in
  the core.

## Credits

DCP-C builds on the Data Compression Primitives project and the same public datasets and
specifications used by the other language ports.

---

This `DEVELOP.md` is checked into the DCP-C repository and kept current as the implementation
grows. It follows the practical style of the Java and Rust ports while adding the C-specific
portability rules and tooling (strict C89, CUDA, DOS, CMake, CTest, coverage, sanitizers and
fuzzing) needed for a portable C library.
