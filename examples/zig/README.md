# Zig native consumer

DCP-C supports both the legacy `@cImport` path (Zig 0.14) and the `zig translate-c` workflow required
by Zig 0.17+, where `@cImport` was removed. Both paths run the same checks from `checks.zig`.

## Zig 0.14 (`@cImport`)

After installing DCP-C to `/your/prefix`:

```bash
zig build-exe examples/zig/main.zig \
  -I/your/prefix/include -L/your/prefix/lib -ldcp -lc \
  -O ReleaseSafe -femit-bin=dcp-zig
./dcp-zig
```

## Zig 0.17+ (`translate-c`)

Generate Zig bindings from the installed public header, then build the translated consumer:

```bash
zig translate-c -I/your/prefix/include /your/prefix/include/dcp/dcp.h \
  > examples/zig/dcp.zig
zig build-exe examples/zig/main_translate.zig \
  -L/your/prefix/lib -ldcp -lc -O ReleaseSafe -femit-bin=dcp-zig-translate
./dcp-zig-translate
rm examples/zig/dcp.zig
```

`dcp.zig` is generated output and is intentionally not committed. The CI translate-c job pins Zig
0.17.1; the existing `@cImport` consumer job pins Zig 0.14.1.

Checks performed by both consumers against the installed library:

- `DCP_EliasGammaSize(42) == 11` (smoke compatibility).
- Primitive fixture vector `elias_gamma 3 = 00100` from `tests/fixtures/golden.txt`, including
  reading the value back.
- Codec fixture vector `huffman 4142 = 904848` from `tests/fixtures/codecs.txt`, checking both
  encoding `4142` and decoding `904848`.
- Huffman roundtrip of the fixture string `compression primitives` (22 bytes) from
  `tests/fixtures/strings.txt`: encoded size is 25 bytes (exact golden bytes checked) and decode
  reproduces all 22 bytes.
