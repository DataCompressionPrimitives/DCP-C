# Video examples

Files:
- `mp4bpc.h`, `mp4bpc.c`, `mp4bp.c`: MP4-style I/P/B frame GOP with LZ and range coding.
- `vvccodec.h`, `vvccodec.c`, `vvc.c`: VVC-style quadtree intra frame codec.
- `nextgen.c`: combined MP4 GOP, latent temporal conditioning, film grain and VVC intra demo.

Build from the repository root (strict C89, no libm):

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/video/mp4bpc.c examples/video/mp4bp.c build-gcc/libdcp.a -o build-agent-ex2/mp4bp
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/video/vvccodec.c examples/video/vvc.c build-gcc/libdcp.a -o build-agent-ex2/vvc
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/video/mp4bpc.c examples/video/vvccodec.c examples/video/nextgen.c build-gcc/libdcp.a -o build-agent-ex2/nextgen
```

Run `mp4bp`, `vvc` and `nextgen` from the repository root or any directory; no external inputs are needed.
