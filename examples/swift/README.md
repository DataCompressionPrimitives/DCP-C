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
