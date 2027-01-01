# DCP-C GPU benchmark

`gpubench.cu` compares representative host DCP codecs with CUDA kernels for parallel-friendly
operations and reports throughput in MB/s. It is a diagnostic benchmark, not a replacement for the
conformance tests.

## Build and run on Windows

Use the x64 MSVC toolchain (not the x86 VS environment; `Platform=x86` and x86 INCLUDE/LIB paths make
`nvcc` select 32-bit `cl.exe` and crash `cudafe++`):

```bat
set Platform=
set INCLUDE=
set LIB=
set LIBPATH=
set PATH=C:\Windows\System32;C:\Windows;C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build
call vcvars64.bat >nul
set PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.9\bin;%PATH%
cmake -S . -B build-x64 -G "Visual Studio 17 2022" -A x64 -DDCP_BUILD_TESTS=OFF -DDCP_BUILD_EXAMPLES=OFF
cmake --build build-x64 --config Release --target dcp
nvcc -std=c++11 -Iinclude bench/gpubench.cu build-x64/Release/DCP.LIB -o build/gpubench.exe
build\gpubench.exe
```

The benchmark verifies CPU codec round trips, the GPU delta encode/decode round trip and equality of
the warp-cooperative and thread-per-stream MTF kernels. The GPU kernels use segmented delta, chunked
MTF and fixed-run RLE decode models to measure parallel-friendly/shared-memory costs; MTF symbol helpers live in the generic core header `dcp/util/mtfutil.h`; CUDA-specific
warp helpers stay outside `include/` in `bench/mtfwarp.cuh`, keeping the CUDA layer thin. The host C codecs remain the reference wire formats.
