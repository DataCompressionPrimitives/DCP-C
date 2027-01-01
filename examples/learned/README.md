# Learned coordinate examples

Files:
- `ttcoord.c`: quantized tensor-train coordinate function with group-wise INT4 packing and contraction.
- `siren.c`: small deterministic sinusoidal coordinate network trained by gradient descent and byte-quantized.

Both examples are self-contained and need no external input. Build from the repository root:

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/learned/ttcoord.c build-gcc/libdcp.a -o build-agent-ex2/ttcoord
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/learned/siren.c build-gcc/libdcp.a -o build-agent-ex2/siren
```
