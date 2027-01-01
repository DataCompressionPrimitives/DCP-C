# GPU device/kernel execution tests

New files:

- `tests/gpudev.h` - shared test vectors, independent host reference formulas, and mismatch reporting.
- `tests/cudadev.cu` - CUDA kernels plus host harness (nvcc).
- `tests/hipdev.cpp` - HIP kernels plus host harness (hipcc).

These are separate from the existing `tests/cuda.cu` and `tests/hip.cpp` compile smokes.

## APIs exercised in device code

- `DCP_BitUtilMask` (boundary counts 0..32 plus saturation values)
- `DCP_BitUtilReverse8` (all 256 byte inputs)
- `DCP_ZigZagEncode32` / `DCP_ZigZagDecode32` (encode, decode, roundtrip)
- `DCP_ZigZagEncode64` / `DCP_ZigZagDecode64` (encode, decode, roundtrip)

Device outputs are copied back to host and compared against independent host formulas. Mismatches print the case index, input, expected value, and actual value.

## Run modes

Both executables support:

- default: run kernels if a GPU is available; otherwise print `SKIP` and exit `0`.
- `--require-gpu` (or `DCP_GPU_REQUIRE=1`): fail with exit `2` if no GPU is available.
- `--compile-only` / `--compile-link-only` (or `DCP_GPU_COMPILE_ONLY=1`, or compile with `-DDCP_GPU_COMPILE_ONLY`): verify compilation/linking only, launch no kernels, require no GPU, exit `0`.
- `--help`

Exit codes: `0` pass or explicit skip, `1` wrong kernel output, `2` runtime/option error or missing required GPU.

## Expected CI invocation

CUDA CI (CUDA toolkit image; can run compile/link mode without a GPU, or default mode on a GPU runner):

```sh
nvcc --version
nvcc -std=c++11 -Iinclude tests/cudadev.cu -o cudadev
./cudadev --compile-only
# On a GPU runner:
./cudadev --require-gpu
```

HIP CI (ROCm image, same architecture as existing smoke):

```sh
hipcc --version
hipcc -std=c++11 -Iinclude --offload-arch=gfx942 -c tests/hipdev.cpp -o hipdev.o
hipcc --offload-arch=gfx942 hipdev.o -o hipdev
./hipdev --compile-only
# On a GPU runner:
./hipdev --require-gpu
```

Linking `build-lib/libdcp.a` is optional for these tests because the tested primitives are header-only; adding it keeps invocation consistent with the existing smoke tests.

## Limitations

- The tests cover the currently marked `DCP_HOST_DEVICE` public helpers only; host-only public APIs are not device-callable.
- GPU execution requires a working driver/runtime and a visible device. Compile-only mode validates compile/link but does not execute kernels.
- Shared build/workflow files were not changed, so these tests must be invoked manually or wired into CI separately.
