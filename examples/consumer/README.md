# Consuming DCP-C

The library installs a single canonical static archive per platform:

- Unix and MinGW: `lib/libdcp.a`; link with `-ldcp`.
- Windows MSVC and DOS/OpenWatcom: `lib/DCP.LIB` (8.3 name); link the library
  directly or use `-ldcp` with a compiler that supports that spelling.

## Unix / MinGW make example

After installing the release archive or configuring with `-DCMAKE_INSTALL_PREFIX=/your/prefix` and running `cmake --build build --target install`:

```bash
make -C examples/consumer PREFIX=/your/prefix
./examples/consumer/consumer
```

The command is equivalent to:

```bash
cc -I/your/prefix/include -std=c89 -pedantic -Wall -Wextra \
   examples/consumer/consumer.c -L/your/prefix/lib -ldcp -o consumer
```

## CMake example

```bash
cmake -S examples/consumer -B consumer-build -DCMAKE_PREFIX_PATH=/your/prefix
cmake --build consumer-build
./consumer-build/consumer
```

## Windows / DOS example

With MSVC, add the installed `include` directory and `DCP.LIB` to the compile:

```bat
cl /I C:\DCP-C\include examples\consumer\consumer.c C:\DCP-C\lib\DCP.LIB /Fe:consumer.exe
```

With Open Watcom for DOS, use `examples/consumer/Makefile.dos` with the installed
`lib/DCP.LIB` and headers.
