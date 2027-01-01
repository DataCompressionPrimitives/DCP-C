# Core examples

Ported from the Java `CodecShowcaseExample`, `ExampleMetrics` and `ExampleStreams` examples.

## Files

- `exmetric.h`, `exmetric.c` - PSNR, SNR and relative error helpers.
- `exstream.h`, `exstream.c` - callback-based byte-stream encode/decode helpers and signed base-128 varint helpers with the Java 5-byte/int32 validation.
- `codshow.c` - runs the same core codec showcase payload as the Java example. Pass `extended` to run the extended codec list as well.

## Build and run

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude -Iexamples/core \
  examples/core/codshow.c examples/core/exstream.c build-gcc/libdcp.a -o build-agent-ex1/ex1show
build-agent-ex1/ex1show
```

`EX_Buffer` results are allocated with `DCP_DefaultAllocator()` and released with `EX_BufferFree()`.
`EX_StreamEncode`/`EX_StreamDecode` take a codec callback matching the C codec signature plus an
opaque user pointer; the buffer carries an explicit length, so empty streams are valid.
