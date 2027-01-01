# Media example

Ported from the Java `Mp3AudioExample` (simplified MP3-style spectral audio pipeline, not a
compliant MPEG Layer III encoder).

## Files

- `mp3aud.c` - generates 2304 mono 16-bit samples at 8000 Hz with `DCP_WaveGeneratorSine`,
  encodes 576-sample granules through DCT, adaptive scalar quantization and range coding, then
  decodes and reports SNR.

## Input/output layout

In memory the audio is a flat array of `dcpI16` samples (mono, host byte order). On the wire the
example stream is MSB-first:

1. Magic bytes `D C P M P 3 01` (7 bytes).
2. 32-bit unsigned sample count.
3. For each 576-sample frame:
   - 32-bit IEEE-754 float bit pattern of the quantization step (written as raw 32-bit unsigned).
   - 32-bit unsigned length of the range-coded payload.
   - Range-coded payload of 576 signed byte quantized coefficients.

The quantized coefficients are interpreted as `dcpI8` on decode, dequantized with
`DCP_ScalarDequantizeBytes`, inverse-DCT transformed, rounded with half-up rounding and clamped to
the 16-bit sample range. The generated waveform uses fundamentals 220, 440 and 880 Hz with the same
exponential envelope as Java.

## Build and run

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude -Iexamples/core \
  examples/media/mp3aud.c examples/core/exmetric.c examples/core/exstream.c \
  build-gcc/libdcp.a -o build-agent-ex1/ex1mp3 -lm
build-agent-ex1/ex1mp3
```
