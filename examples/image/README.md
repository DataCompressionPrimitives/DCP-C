# Image examples

Ported from the Java image examples. All files use portable C89 helpers in place of Java standard
library image/audio classes.

## Files

- `pngmain.c` - `PngDecodingExample` demo (16x12 RGB image with scanline filters 0..4).
- `pngwrt.h`, `pngwrt.c` - minimal RGB PNG writer. Deflate output uses valid stored blocks; CRC32
  uses `DCP_CrcCreateCrc32`/`DCP_CrcCompute`.
- `pngdec.h`, `pngdec.c` - PNG decoder for non-interlaced 8-bit grayscale (color type 0), RGB
  (2) and RGBA (6). Verifies chunk CRC, zlib header and Adler-32, and supports stored, fixed and
  dynamic DEFLATE blocks plus all five PNG filters via `DCP_PredictiveFilterDecode`.
- `jpgshow.c` - `JpegEncodingExample` demo (64x48 grayscale).
- `jpgenc.h`, `jpgenc.c` - baseline grayscale JPEG encoder (DCT, standard quantization table,
  standard DC/AC Huffman tables, byte stuffing).
- `jp2show.c` - `Jpeg2000Example` demo (64x48 grayscale wavelet pipeline).
- `jp2enc.h`, `jp2enc.c` - simplified JPEG 2000-style CDF 9/7 lifting wavelet codec using
  `DCP_ScalarQuantize`, signed varints and `DCP_RangeEncode`/`DCP_RangeDecode`.
- `lvqimg.c` - `LvqImageExample` adaptive LVQ codebook demo.

## Pixel and stream layouts

- PNG RGB input/output (`PngWriteRgb`) uses `dcpU32` pixels in `0x00RRGGBB` order; decoded `argb`
  entries are `0xAARRGGBB`. The writer emits an 8-bit RGB (color type 2), non-interlaced PNG.
- JPEG and JPEG 2000 grayscale inputs are `dcpI32` pixel arrays of `0..255` values in row-major
  order.
- JPEG 2000 example stream (MSB-first): magic `D C P J 2 K 01` (7 bytes), 16-bit width, 16-bit
  height, 8-bit wavelet levels, 64-bit IEEE-754 double quantization step, 32-bit signed-varint byte
  length, 32-bit compressed byte length, then range-coded signed varint bytes of quantized wavelet
  coefficients.
- LVQ stream (MSB-first): 16-bit width, 16-bit height, 8-bit block size, 8-bit codebook count,
  `count * blockSize * blockSize` 8-bit codebook entries, then one packed index per block
  (bit width is the minimum bits needed for `codeCount - 1`, minimum 1).

## Build and run

From the DCP-C root, with `build-gcc/libdcp.a` built:

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude \
  examples/image/pngmain.c examples/image/pngdec.c examples/image/pngwrt.c \
  build-gcc/libdcp.a -o build-agent-ex1/ex1png -lm
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude \
  examples/image/jpgshow.c examples/image/jpgenc.c \
  build-gcc/libdcp.a -o build-agent-ex1/ex1jpg -lm
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude -Iexamples/core \
  examples/image/jp2show.c examples/image/jp2enc.c examples/core/exmetric.c \
  examples/core/exstream.c build-gcc/libdcp.a -o build-agent-ex1/ex1jp2 -lm
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude -Iexamples/core \
  examples/image/lvqimg.c examples/core/exmetric.c \
  build-gcc/libdcp.a -o build-agent-ex1/ex1lvq -lm
```

## Limitations

- The PNG writer uses uncompressed stored DEFLATE blocks for portability, so files are valid but
  larger than zlib-compressed output.
- PNG decoding supports non-interlaced 8-bit color types 0, 2 and 6 only.
- JPEG encoding is baseline grayscale only; JPEG 2000 and LVQ are simplified example codecs, not
  full ISO codestream implementations.
