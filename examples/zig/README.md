# Zig native consumer

After installing DCP-C to `/your/prefix`:

```bash
zig build-exe examples/zig/main.zig \
  -I/your/prefix/include -L/your/prefix/lib -ldcp -lc \
  -O ReleaseSafe -femit-bin=dcp-zig
./dcp-zig
```

`main.zig` imports `dcp/dcp.h` with `@cImport` and calls `DCP_EliasGammaSize` from `libdcp.a`.
