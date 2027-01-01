# DNA example

Ported from the Java `DnaCompressionExample` and `DNASymbol` examples.

## Files

- `dnacomp.c` - contains the DNA symbol singletons, 2-bit symbol read/write helpers, and the
  TP53 fragment encode/decode demo. It uses `DCP_SymbolSequenceWriteWithKey` /
  `DCP_SymbolSequenceRead`, matching the Java canonical-Huffman symbol sequence format.

## Symbol layout

Four unique singletons represent `A`, `C`, `G`, `T`. Their `DCP_Symbol` index value is deliberately
`0` for all four, mirroring Java; the key (`0..3`) identifies the base and is used by the symbol
sequence key callback. Standalone `DNA_SymbolWrite`/`DNA_SymbolRead` encode one base in two bits in
key order `A=0, C=1, G=2, T=3` (MSB first).

## Build and run

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude -Iexamples/core \
  examples/dna/dnacomp.c examples/core/exstream.c build-gcc/libdcp.a -o build-agent-ex1/ex1dna
build-agent-ex1/ex1dna
```

Expected output: 500 bases -> 157 bytes (31.4% of raw bases), roundtrip=true.
