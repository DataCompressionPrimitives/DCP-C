# Swift native consumer

After installing DCP-C to `/your/prefix`:

```bash
swiftc -I examples/swift -I /your/prefix/include \
  -L /your/prefix/lib -ldcp examples/swift/main.swift \
  -o dcp-swift
./dcp-swift
```

`module.modulemap` exposes the installed `dcp/dcp.h` facade as the Swift module `DCP`, linked against
`libdcp.a` (or `DCP.LIB` on Windows toolchains that support Swift).

`main.swift` is a self-contained integration check. On success it prints the Huffman size and
exits 0; any failed status, status mismatch, size mismatch or byte mismatch ends in `fatalError`
(nonzero exit).

Checks performed against the installed library:

- `DCP_EliasGammaSize(42) == 11` (smoke compatibility).
- Primitive fixture vector `elias_gamma 3 = 00100` from `tests/fixtures/golden.txt`, including
  reading the value back.
- Codec fixture vector `huffman 4142 = 904848` from `tests/fixtures/codecs.txt`, checking both
  encoding `4142` and decoding `904848`.
- Huffman roundtrip of the fixture string `compression primitives` (22 bytes) from
  `tests/fixtures/strings.txt`: encoded size is 25 bytes (exact golden bytes checked) and decode
  reproduces all 22 bytes.

The vectors are embedded in `main.swift` so no fixture files are needed at runtime.
