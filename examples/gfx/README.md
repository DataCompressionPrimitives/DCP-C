# Graphics examples

Files:
- `tpotobj.h`, `tpotobj.c`: Utah teapot OBJ loader.
- `teapot.obj`: bundled public-domain teapot fixture copied from the Java example resources.
- `teapot.c`: vertex Morton ordering and frame-of-reference compression.
- `tgraph.c`: undirected vertex graph, Morton reordering, CSR delta varints and range coding.
- `tpsplats.h`, `tpsplats.c`: build Gaussian splats from teapot vertices.
- `splatlod.c`: splat clustering with parent proxies and wavelet attribute atlas round trip.
- `splatfnt.c`: progressive splat cluster streaming with XOR fountain symbols.
- `eventcam.c`: synthetic event-camera stream, Morton ordering and quadtree timestamp deltas.

Input: all teapot examples read `examples/gfx/teapot.obj` by default. They also try `gfx/teapot.obj` and `teapot.obj`
relative to the working directory. An optional path may be passed as the first command-line argument.

Build from the repository root:

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/gfx/tpotobj.c examples/gfx/teapot.c build-gcc/libdcp.a -o build-agent-ex2/teapot
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/gfx/tpotobj.c examples/gfx/tgraph.c build-gcc/libdcp.a -o build-agent-ex2/tgraph
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/gfx/tpotobj.c examples/gfx/tpsplats.c examples/gfx/splatlod.c build-gcc/libdcp.a -o build-agent-ex2/splatlod
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/gfx/tpotobj.c examples/gfx/tpsplats.c examples/gfx/splatfnt.c build-gcc/libdcp.a -o build-agent-ex2/splatfnt
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/gfx/eventcam.c build-gcc/libdcp.a -o build-agent-ex2/eventcam
```
